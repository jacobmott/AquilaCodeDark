#include "AquilaOrbitStage.h"
#include "AquilaAtlasData.h"
#include "AquilaHullLayout.h"
#include "AquilaShipyard.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include <initializer_list>

namespace AquilaYardArt
{
    // Stations along a 1,000-unit keel. Shifting a station's centerline lets the same
    // hard-edged eight-sided section form both swept fins and curved engine fairings.
    struct FStation
    {
        double X,Y,Z,Width,Height;
        FVector At(int32 Index) const
        {
            constexpr double U[]={.63,1.,1.,.63,-.63,-1.,-1.,-.63};
            constexpr double V[]={1.,.4,-.4,-1.,-1.,-.4,.4,1.};
            return {X,Y+U[Index]*Width,Z+V[Index]*Height};
        }
    };

    struct FPlating
    {
        int32 Half=0;
        TArray<FVector> Vertices,Normals;
        TArray<int32> Indices;

        void Triangle(FVector A,FVector B,FVector C,FVector Outside)
        {
            FVector Normal=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
            if (Normal.Dot(Outside)<0.)
            {
                Swap(B,C);
                Normal=-Normal;
            }
            const int32 Start=Vertices.Num();
            Vertices.Add(A);
            Vertices.Add(B);
            Vertices.Add(C);
            for (int32 I=0; I<3; ++I) Normals.Add(Normal);
            Indices.Add(Start);
            Indices.Add(Start+2);
            Indices.Add(Start+1);
        }

        void Loft(std::initializer_list<FStation> Rows)
        {
            // Each loft is monotone along the keel. Insert the break station
            // once in the pooled mesh, closing the cut with the usual end cap.
            if (!Half) { Join(Rows.begin(),Rows.end()); return; }
            TArray<FStation,TInlineAllocator<8>> Clipped;
            for (auto* P=Rows.begin();P!=Rows.end();++P)
            {
                if (P!=Rows.begin() && P[-1].X<0. && P->X>0.)
                {
                    const auto& A=P[-1];
                    const double F=-A.X/(P->X-A.X);
                    Clipped.Add({0.,FMath::Lerp(A.Y,P->Y,F),FMath::Lerp(A.Z,P->Z,F),
                        FMath::Lerp(A.Width,P->Width,F),FMath::Lerp(A.Height,P->Height,F)});
                }
                if (P->X*Half>=0.) Clipped.Add(*P);
            }
            if (Clipped.Num()>1) Join(Clipped.GetData(),Clipped.GetData()+Clipped.Num());
        }

        void Join(const FStation* Begin,const FStation* End)
        {
            for (const auto* P=Begin; P!=End; ++P)
            {
                const bool First=P==Begin, Last=P+1==End;
                const FVector Axis(P->X,P->Y,P->Z);
                for (int32 I=0; I<8; ++I)
                {
                    const int32 J=(I+1)%8;
                    const FVector A=P->At(I), B=P->At(J);
                    if (First || Last)
                        Triangle(A,B,Axis,First ? -FVector::ForwardVector : FVector::ForwardVector);
                    if (Last) continue;
                    const FVector C=P[1].At(J), D=P[1].At(I);
                    const FVector Outside=(A+B)*.5-Axis;
                    Triangle(A,B,C,Outside);
                    Triangle(A,C,D,Outside);
                }
            }
        }
    };

    static void Build(UProceduralMeshComponent* Mesh,int32 Tier,int32 Half)
    {
        FPlating Skin,Spine;
        Skin.Half=Spine.Half=Half;
        if (Tier==0)
        {
            // Cutter. Blunt bow, exposed engine yoke and two raised salvage booms.
            Spine.Loft({{-445,0,-7,91,53},{-205,0,0,154,83},{186,0,-14,142,72},{455,0,-6,54,44}});
            Skin.Loft({{-168,0,7,132,87},{82,0,9,154,93},{319,0,5,115,67},{493,0,-1,49,32}});
            Skin.Loft({{-416,0,0,70,66},{-283,0,19,91,62},{-193,0,18,90,46}});
            for (double S : {-1.,1.})
            {
                Skin.Loft({{-483,178*S,0,63,54},{-362,188*S,7,83,74},{-135,165*S,14,82,64},{-38,120*S,16,44,38}});
                Spine.Loft({{-325,105*S,-5,76,32},{-148,134*S,-7,102,56},{101,149*S,-12,35,26}});
                Skin.Loft({{18,151*S,0,24,40},{137,169*S,18,34,39},{345,148*S,3,18,16}});
            }
        }
        else if (Tier==1)
        {
            // Corvette. Needle nose with two long swept wings and a dorsal fin.
            Spine.Loft({{-492,0,-8,69,52},{-270,0,-2,126,77},{89,0,-13,104,70},{481,0,-8,19,19}});
            Skin.Loft({{-315,0,24,93,51},{-79,0,10,130,78},{258,0,3,84,45},{505,0,-1,24,13}});
            Skin.Loft({{-397,0,148,16,14},{-284,0,100,29,48},{-150,0,44,32,33}});
            for (double S : {-1.,1.})
            {
                Spine.Loft({{-440,288*S,3,29,26},{-303,191*S,5,96,35},{-45,117*S,3,91,36},{115,91*S,9,34,24}});
                Skin.Loft({{-472,298*S,8,24,38},{-314,266*S,13,66,56},{-165,219*S,8,43,33},{86,100*S,22,33,16}});
                Skin.Loft({{-161,146*S,-11,62,44},{43,121*S,-6,43,42},{324,69*S,-5,13,11}});
            }
        }
        else
        {
            // Frigate. Armored side hangars and a stepped bridge over a split prow.
            Spine.Loft({{-493,0,0,111,62},{-382,0,-3,191,78},{202,0,-3,176,66},{346,0,-16,94,31}});
            Skin.Loft({{-367,0,25,149,61},{-165,0,32,147,85},{182,0,14,118,52},{322,0,1,91,31}});
            Skin.Loft({{-261,0,90,59,33},{-183,0,135,64,42},{-37,0,82,48,33}});
            for (double S : {-1.,1.})
            {
                Spine.Loft({{-489,201*S,4,66,39},{-175,213*S,3,69,61},{166,177*S,-10,65,39},{341,124*S,-8,38,18}});
                Skin.Loft({{-429,200*S,23,79,56},{-252,208*S,19,91,75},{-97,206*S,26,74,61}});
                Skin.Loft({{-73,207*S,18,71,57},{108,174*S,12,83,61},{258,143*S,4,50,31}});
                Skin.Loft({{102,109*S,-7,61,39},{342,84*S,-4,62,51},{492,61*S,-14,33,27}});
            }
        }
        int32 Slot=0;
        for (auto* Panel : {&Skin,&Spine})
            Mesh->CreateMeshSection(Slot++,Panel->Vertices,Panel->Indices,Panel->Normals,{},{},{},false);
    }
}

void AAquilaOrbitStage::PlateHull(int32 Tier,const FVector& At,const FQuat& Turn,double Size,int32 Half)
{
    using namespace AquilaOrbitArt;
    const int32 Kind=Tier+(Half<0 ? 4 : Half>0 ? 8 : 0);
    int32 Index=DrawnHulls;
    while (Index<HullClasses.Num() && HullClasses[Index]!=Kind) ++Index;
    if (Index==HullPool.Num())
    {
        auto* Hull=NewObject<UProceduralMeshComponent>(this);
        Hull->SetupAttachment(RootComponent);
        Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hull->SetGenerateOverlapEvents(false);
        Hull->SetCanEverAffectNavigation(false);
        Hull->SetCastShadow(false);
        AquilaYardArt::Build(Hull,Tier,Half);
        Hull->SetMaterial(0,Effects[Alloy]->GetMaterial(0));
        Hull->SetMaterial(1,Effects[Dark]->GetMaterial(0));
        Hull->RegisterComponent();
        HullPool.Add(Hull);
        HullClasses.Add(Kind);
    }
    HullClasses.Swap(DrawnHulls,Index);
    HullPool.Swap(DrawnHulls,Index);
    auto* Hull=HullPool[DrawnHulls++].Get();
    Hull->SetRelativeTransform(FTransform(Turn,At,FVector(Size)));
    Hull->SetVisibility(true);
}

void AAquilaOrbitStage::DrawHull(int32 Tier,const FVector& At,const FQuat& Turn,double Length,bool Friendly)
{
    using namespace AquilaOrbitArt;
    if (Tier>=3)
    {
        // Retain the reviewed research hull, including its open bays and surface finishes.
        const FTransform Pose(Turn,At,FVector(Length/AquilaHulls::KeelLength));
        const auto& Hull=AquilaHulls::Layout(!Friendly);
        Place(Friendly ? Delta : Glacier,Hull.MeshToShip*Pose);
        for (int32 I : {6,14,26})
        {
            const auto Mount=Hull.Guns[I]*Pose;
            const FVector Base=Mount.GetLocation();
            const FQuat Aim=Mount.GetRotation();
            Shape(Dark,Base,FVector(.052,.04,.024)*Length,Aim);
            for (double S : {-1.,1.})
            {
                const FVector Start=Base+Aim.RotateVector(FVector(.018,.01*S,.005)*Length);
                Segment(Alloy,Start,Start+Aim.GetForwardVector()*.042*Length,Length*.008);
            }
        }
        return;
    }

    // Pool immutable geometry by class. No collision, navigation or per-frame mesh cooking.
    const double Size=Length/1000.;
    PlateHull(Tier,At,Turn,Size,0);
    const int32 Trim=Friendly ? Blue : Scarlet;
    const int32 Bridge=Friendly ? Mint : Amber;
    auto Local=[&](FVector V){return At+Turn.RotateVector(V*Size);};
    auto Block=[&](int32 Kind,FVector Offset,FVector Dimensions)
    {
        Shape(Kind,Local(Offset),Dimensions*Size,Turn);
    };
    auto Line=[&](int32 Kind,FVector A,FVector B,double Width)
    {
        Segment(Kind,Local(A),Local(B),Width*Size);
    };
    const FVector BridgeBase=Tier==0 ? FVector(98,0,93) : Tier==1 ? FVector(7,0,76) : FVector(-161,0,158);
    Block(Canopy,BridgeBase,{157,134,69});
    Block(Dark,BridgeBase+FVector(-19,0,32),{109,91,12});
    Block(Bridge,BridgeBase+FVector(68,0,8),{12,65,10});
    for (double S : {-1.,1.})
    {
        const FVector Mount=Tier==0 ? FVector(-483,178*S,0) :
            Tier==1 ? FVector(-465,298*S,7) : FVector(-489,201*S,4);
        Block(Dark,Mount,{43,81,74});
        Block(Trim,Mount-FVector(21,0,0),{23,71,51});
        Block(White,Mount-FVector(34,0,0),{9,47,24});
        Line(Trim,Mount-FVector(39,0,0),Mount-FVector(103,0,0),17.);
        const FVector Gun=Tier==0 ? FVector(139,167*S,58) :
            Tier==1 ? FVector(-185,219*S,46) : FVector(74,181*S,84);
        Block(Dark,Gun,{86,65,41});
        Block(Alloy,Gun+FVector(6,0,21),{62,54,15});
        for (double Barrel : {-14.,14.})
        {
            const FVector Breech=Gun+FVector(33,Barrel,9);
            Line(Dark,Breech,Breech+FVector(95,0,0),14.);
            Block(Trim,Breech+FVector(95,0,0),{14,17,17});
        }
        Line(Bridge,BridgeBase+FVector(47,52*S,5),BridgeBase+FVector(-39,56*S,5),10.);
        if (Tier==0)
        {
            Line(Trim,{-369,252*S,15},{-114,215*S,21},19.);
            Line(Trim,{129,149*S,22},{356,95*S,7},14.);
            for (int32 I=0; I<3; ++I)
                Block(Dark,{-330.+51.*I,172*S,82},{27,91,17});
        }
        else if (Tier==1)
        {
            Line(Trim,{-412,315*S,34},{-292,307*S,58},19.);
            Line(Trim,{-259,289*S,56},{79,128*S,26},14.);
            Line(Trim,{110,88*S,28},{401,32*S,14},11.);
            Block(Dark,{-438,52*S,8},{105,63,60});
            Block(Trim,{-498,52*S,8},{18,48,40});
        }
        else
        {
            Line(Trim,{130,257*S,11},{405,123*S,-5},19.);
            Line(Trim,{-389,284*S,16},{-120,286*S,20},20.);
            Block(Dark,{-78,219*S,60},{31,116,33});
            for (int32 I=0; I<4; ++I)
                Block(Bridge,{-348.+41.*I,261*S,71},{22,17,15});
            Line(Dark,{-193,37*S,170},{-202,37*S,225},9.);
            Block(Trim,{-202,37*S,225},{16,16,16});
        }
    }
}

void AAquilaOrbitStage::DrawMiner(const FVector& At,const FVector& Facing,const FVector& Dock,float Seconds)
{
    using namespace AquilaOrbitArt;
    const FQuat Turn=Facing.ToOrientationQuat();
    auto Local=[&](double X,double Y,double Z){return At+Turn.RotateVector(FVector(X,Y,Z));};
    // Survey tug. Warm ore drums distinguish it from the mint-lit salvage shuttle.
    Shape(Dark,At,{104.,44.,28.},Turn);
    Shape(Alloy,Local(14,0,15),{64.,48.,14.},Turn);
    Shape(Canopy,Local(37,0,20),{33.,39.,21.},Turn);
    for (double S : {-1.,1.})
    {
        Shape(Alloy,Local(-12,S*26,3),{29.,42.,18.},Turn);
        Shape(Dark,Local(-13,S*40,3),{76.,19.,18.},Turn);
        Shape(Amber,Local(-54,S*40,3),{11.,15.,12.},Turn);
        Shape(Amber,Local(37,S*20,3),{9.,9.,9.},Turn);
        Shape(Canopy,Local(-22,S*10,23),{54.,23.,25.},Turn);
        for (double X : {-38.,-9.}) Shape(Amber,Local(X,S*10,23),{6.,24.,25.},Turn);
    }
    const FVector Offset=At-FVector(0.,0.,36.);
    for (int32 I=0; I<3; ++I)
    {
        const double Angle=Seconds*1.6+UE_TWO_PI*I/3.;
        auto Pin=[&](double A){return Offset+FVector(67.*FMath::Cos(A),67.*FMath::Sin(A),0.);};
        Segment(Amber,Pin(Angle),Pin(Angle+.52),4.);
        Segment(Amber,Pin(Angle+.52),Pin(Angle+1.04),4.);
    }
    if (FVector::DistSquared(At,Dock)<FMath::Square(125.))
    {
        const FVector Head=Dock+FVector(0.,0.,89.);
        Segment(Amber,Dock,Head,4.);
        Shape(White,FMath::Lerp(Dock,Head,FMath::Frac(Seconds*1.7)),FVector(11.));
    }
}

void AAquilaOrbitStage::RenderYard(const FAquilaAtlasWorld& World,const FAquilaBase* Yard,float Seconds)
{
    using namespace AquilaOrbitArt;
    StartFrame(World,Seconds,YardEye);
    DrawHorizon(YardEye,World);
    const int32 Tier=Yard ? FMath::Clamp(Yard->Fit.Tier,0,3) : 0;
    const int32 City=Yard ? FMath::Clamp(Yard->City,1,3) : 0;

    // A radial truss carries processing blocks, docking spurs and moving traffic.
    // Keep the center clear so the selected ship remains legible across all tiers.
    auto Radial=[](double A,double R,double Z)
    {
        return FVector(R*FMath::Cos(A),R*FMath::Sin(A),Z);
    };
    auto Hoop=[&](int32 Kind,double R,double Z,double Width,double Spin,bool Broken)
    {
        constexpr int32 Steps=48;
        constexpr double Step=UE_TWO_PI/Steps;
        for (int32 I=0; I<Steps; ++I)
        {
            if (Broken && I%4==3) continue;
            const double A=Spin+I*Step;
            Segment(Kind,Radial(A,R,Z),Radial(A+Step,R,Z),Width);
        }
    };
    Hoop(Dark,576.,-87.,66.,0.,false);
    Hoop(Alloy,579.,-55.,21.,0.,false);
    Hoop(Blue,615.,-91.,3.,0.,true);
    Hoop(Ice,525.,-31.,5.,-Seconds*.07,true);
    Hoop(Alloy,234.,-45.,26.,0.,false);
    Hoop(Mint,235.,-24.,8.,Seconds*.31,true);
    if (!Yard)
    {
        // A survey buoy marks the planned berths before a local city exists.
        for (int32 I=0; I<6; ++I)
        {
            const double A=UE_TWO_PI*I/6.;
            Segment(Dark,Radial(A,235.,-49.),Radial(A,581.,-49.),34.);
            const FVector Tip=Radial(A,576.,42.);
            Segment(Alloy,Radial(A,576.,-65.),Tip,22.);
            Shape(Amber,Tip,FVector(31.),FRotator(45.,Seconds*45.,45.).Quaternion());
            for (double S : {-1.,1.})
            {
                Segment(Dark,Radial(A+.16*S,576.,-76.),Tip-FVector(0,0,25),11.);
                Segment(Ice,Radial(A+.09*S,541.,-59.),Radial(A+.04*S,269.,-45.),5.);
            }
            const FVector Arch=Radial(A,176.,98.);
            Segment(Alloy,Radial(A,235.,-49.),Arch,22.);
            Segment(Mint,Arch,Radial(A,146.,116.),12.);
            Shape(Dark,Radial(A,574.,-76.),{98.,116.,71.},FQuat(FVector::UpVector,A));
        }
        // A floating colony seed waits inside the open launch cradle.
        const FVector Core(0.,0.,48.+10.*FMath::Sin(Seconds*1.8));
        Shape(Canopy,Core,FVector(161.));
        const FQuat Spin(FVector::UpVector,Seconds*.65);
        Shape(Mint,Core,FVector(206.,14.,14.),Spin);
        Shape(Mint,Core,FVector(14.,206.,14.),Spin);
        Shape(Mint,Core,FVector(14.,14.,206.));
        Hoop(Alloy,102.,Core.Z,12.,Seconds*.17,true);
        Hoop(Ice,106.,Core.Z,7.,-Seconds*.22,true);
        Hoop(Mint,214.,72.+51.*FMath::Sin(Seconds*1.8),6.,Seconds*.45,true);
        FinishFrame();
        return;
    }
    const bool Ready=Yard->Fleet[Tier]>0;
    TArray<int32,TInlineAllocator<2>> Reserves;
    for (int32 Rank=3; Rank>=0 && Reserves.Num()<2; --Rank)
    {
        const int32 Available=Yard->Fleet[Rank]-int32(Rank==Tier && Ready);
        for (int32 I=0; I<Available && Reserves.Num()<2; ++I) Reserves.Add(Rank);
    }
    if (City>1)
    {
        Hoop(Dark,687.,-114.,34.,0.,false);
        Hoop(Amber,706.,-116.,6.,0.,true);
    }
    if (City>2)
    {
        Hoop(Alloy,744.,-85.,21.,0.,false);
        Hoop(Ice,761.,-84.,6.,Seconds*.17,true);
    }

    for (int32 I=0; I<12; ++I)
    {
        const double A=I*UE_TWO_PI/12.;
        const FQuat Axis(FVector::UpVector,A);
        Segment(Dark,Radial(A,155.,-97.),Radial(A,City>1 ? 696. : 574.,-97.),48.);
        Segment(Alloy,Radial(A,217.,-57.),Radial(A,565.,-57.),21.);
        Segment(Ice,Radial(A,274.,-44.),Radial(A,428.,-44.),5.);
        Shape(Dark,Radial(A,576.,-103.),{121.,136.,119.},Axis);
        Shape(Alloy,Radial(A,576.,-45.),{113.,121.,27.},Axis);
        Shape(Amber,Radial(A,640.,-76.),{6.,68.,3.},Axis);
        // Skirt braces and a backlit service tunnel continue under the ring.
        const FVector Foot=Radial(A,572.,-151.);
        Segment(Dark,Foot,Radial(A,141.,-240.),19.);
        Segment(Alloy,Foot,Radial(A+UE_PI/6.,576.,-146.),17.);
        for (double S : {-1.,1.})
        {
            Segment(Alloy,Foot,Radial(A+S*.22,577.,-64.),11.);
            Shape(Dark,Radial(A+S*.071,579.,-27.),{87.,20.,18.},Axis);
        }
        const FVector Hatch=Radial(A,576.,-26.);
        Shape(Dark,Hatch,{61.,48.,14.},Axis);
        Shape(I%3 ? Ice : Amber,Hatch+FVector(0,0,8),{40.,7.,3.},Axis);
        if (I%3==0 || City==3)
        {
            Shape(Dark,Radial(A,573.,-181.),{94.,79.,99.},Axis);
            Shape(Blue,Radial(A,573.,-227.),{96.,82.,16.},Axis);
        }
    }
    Shape(Dark,{0.,0.,-108.},{320.,320.,87.},FRotator(0.,45.,0.).Quaternion());
    Shape(Dark,{0.,0.,-205.},{307.,307.,132.});
    Shape(Alloy,{0.,0.,-267.},{277.,277.,21.});
    Hoop(Blue,107.,-281.,7.,-Seconds*.3,true);
    Shape(Canopy,{0.,0.,-279.},{169.,169.,153.});
    Shape(Canopy,{0.,0.,-69.},{350.,350.,97.});
    Hoop(Blue,143.,-27.,8.,Seconds*.23,true);
    for (int32 I=0; I<6; ++I)
    {
        const double A=I*UE_TWO_PI/6.;
        const FVector Tip=Radial(A,202.,53.+21.*FMath::Sin(Seconds*1.5+I));
        Segment(Alloy,Radial(A,202.,-67.),Tip,25.);
        Shape(Mint,Tip,{21.,21.,17.});
    }

    // The sockets retain a small unpowered model of the machine they take.
    // Recovered hardware lights the clamps. Only installed parts move.
    for (int32 Slot=0; Slot<2; ++Slot)
    {
        const double Side=Slot ? 1. : -1.;
        const int32 Bit=Slot ? AquilaShipyard::Relay : AquilaShipyard::Recycler;
        const bool Fitted=(Yard->Installed&Bit)!=0;
        const bool Owned=(Yard->Recovered&Bit)!=0;
        const int32 Lamps=Fitted ? Mint : Owned ? Amber : Ice;
        const double Scale=Fitted ? 1. : Owned ? .71 : .46;
        const FVector Hub(-676.,Side*411.,-45.);
        Segment(Dark,{-429.,Side*298.,-95.},Hub,64.);
        Shape(Dark,Hub,{178.,179.,59.});
        Shape(Alloy,Hub+FVector(0,0,30),{163.,162.,12.});
        const FVector Mount=Hub+FVector(0.,0.,38.);
        for (double S : {-1.,1.})
        {
            Segment(Alloy,Hub+FVector(38.,S*64.,-18.),{-422.,Side*301.+S*55.,-112.},14.);
            Shape(Alloy,Hub+FVector(-57.,S*67.,-28.),{59.,39.,52.});
            Shape(Dark,Hub+FVector(-74.,S*67.,-29.),{31.,29.,33.});
            Shape(Lamps,Hub+FVector(-91.,S*67.,-29.),{5.,17.,23.});
            for (double X : {-1.,1.})
            {
                const FVector Jaw=Mount+FVector(72.*X,72.*S,4.);
                const FQuat Yaw(FVector::UpVector,X*S*UE_PI*.25);
                Shape(Dark,Jaw,{26.,52.,25.},Yaw);
                Shape(Lamps,Jaw+FVector(0,0,14),{7.,35.,5.},Yaw);
            }
        }
        for (int32 I=0; I<6; ++I)
            Shape(Alloy,Hub+FVector(-90.,20.*I-50.,0.),{7.,13.,30.},FRotator(0.,0.,29.).Quaternion());
        auto RingAt=[&](FVector Origin,FQuat Tilt,int32 Material,double Radius,double Width,double Angle)
        {
            auto PointAt=[&](double Arc)
            {
                return Origin+Tilt.RotateVector(FVector(FMath::Cos(Arc),FMath::Sin(Arc),0.)*Radius);
            };
            for (int32 J=0; J<16; ++J)
                Segment(Material,PointAt(Angle+J*UE_PI/8.),PointAt(Angle+(J+1)*UE_PI/8.),Width);
        };
        RingAt(Mount,FQuat::Identity,Lamps,70.,9.,0.);
        const FVector Top=Mount+FVector(0.,0.,(Slot ? 97. : 145.)*Scale);
        Segment(Dark,Mount,Top,(Slot ? 29. : 68.)*Scale);
        const double Clock=Fitted ? Seconds : 0.;
        if (!Slot)
        {
            for (int32 J=0; J<3; ++J)
            {
                const FVector Lift=Top-FVector(0.,0.,48.*J*Scale);
                const double Spin=(J==1 ? -1. : 1.)*Clock+J*.3;
                RingAt(Lift,FQuat::Identity,Alloy,57.*Scale,17.*Scale,Spin);
                RingAt(Lift-FVector(0.,0.,12.*Scale),FQuat::Identity,Fitted ? Mint : Dark,52.*Scale,10.*Scale,Spin);
                for (int32 K=0; K<4; ++K)
                {
                    const FQuat Q(FVector::UpVector,Spin+K*UE_PI*.5);
                    const FVector Tooth=Lift+Q.RotateVector({66.,0.,-9.})*Scale;
                    Shape(Dark,Tooth,FVector(20.,34.,33.)*Scale,Q);
                    Shape(K ? Alloy : Lamps,Tooth+Q.GetForwardVector()*(11.*Scale),FVector(4.,22.,21.)*Scale,Q);
                }
            }
            // A toothed throat with luminous material passing into the mill.
            Shape(Canopy,Top,FVector(105.,105.,27.)*Scale);
            Shape(Fitted ? Mint : Dark,Top+FVector(0.,0.,10.*Scale),FVector(39.,39.,24.)*Scale,
                  FRotator(0.,Clock*55.,0.).Quaternion());
            if (Fitted && Yard->Production(FDateTime::UtcNow().ToUnixTimestamp())<AquilaShipyard::BufferSeconds)
            {
                for (int32 J=0; J<5; ++J)
                {
                    const double T=FMath::Frac(Seconds*.83+J*.2);
                    const FVector Grain=Top+Radial(Seconds+J*2.4,28.*(1.-T),48.-43.*T);
                    Shape(J%2 ? Alloy : Mint,Grain,FVector(10.),FRotator(T*209.,J*44.,T*90.).Quaternion());
                }
            }
        }
        else
        {
            // The feed horn and outer rim share the same tracking gimbal.
            const FQuat Q=FRotator(0.,110.+Clock*24.,50.).Quaternion();
            const FVector Axis=Q.RotateVector(FVector::UpVector);
            for (double S : {-1.,1.})
            {
                Segment(Alloy,Mount+FVector(0.,S*56.*Scale,0.),Top,9.*Scale);
                Segment(Alloy,Mount+FVector(S*56.*Scale,0.,0.),Top,9.*Scale);
            }
            Shape(Canopy,Top,FVector(43.)*Scale);
            RingAt(Top+Axis*(31.*Scale),Q,Owned ? Lamps : Dark,97.*Scale,9.*Scale,0.);
            RingAt(Top+Axis*(13.*Scale),Q,Alloy,61.*Scale,11.*Scale,0.);
            for (int32 K=0; K<12; ++K)
            {
                const double A=K*UE_PI/6.;
                const FVector Rib=Q.RotateVector(Radial(A,1.,0.));
                const FVector Bend=Top+(Rib*61.+Axis*13.)*Scale;
                Segment(Alloy,Top,Bend,8.*Scale);
                Segment(Alloy,Bend,Top+(Rib*97.+Axis*31.)*Scale,8.*Scale);
                if (K%3==0)
                    Segment(Owned ? Ice : Dark,Bend,Top+Axis*(75.*Scale),3.*Scale);
            }
            Segment(Owned ? White : Alloy,Top,Top+Axis*(82.*Scale),6.*Scale);
            Shape(Owned ? Amber : Dark,Top+Axis*(82.*Scale),FVector(23.*Scale),Q);
            if (Fitted)
            {
                const double Pulse=FMath::Frac(Seconds*.72);
                RingAt(Top+Axis*(72.+Pulse*37.),Q,Ice,10.+Pulse*33.,4.-Pulse*3.,0.);
            }
        }
    }

    // Each district has a stable address. Expanding the yard adds new buildings
    // to the same skyline instead of replacing an old district with a random one.
    FRandomStream Stream(15173+World.Galaxy*131);
    for (double S : {-1.,1.})
    {
        auto Spire=[&](FVector Base,double Height,double Width,int32 Accent)
        {
            const FVector Tip=Base+FVector(0.,0.,Height);
            Shape(Dark,Base+FVector(0.,0.,Height*.5),FVector(Width*1.25,Width,Height));
            Shape(Alloy,Tip-FVector(0.,0.,11.),FVector(Width*1.33,Width*1.1,23.));
            Shape(Accent,Tip-FVector(0.,0.,32.),FVector(Width*1.27,Width*1.04,3.));
            const FVector Edge=Base+FVector(-Width*.63,S*Width*.32,0.);
            Segment(Alloy,Edge,Edge+FVector(0.,0.,Height-22.),8.);
            for (int32 I=0; I<int32(Height/6.)-1; ++I)
            {
                const FVector Window=Base+FVector(-Width*.63,-S*Width*.07,16.+6.*I);
                if ((I+int32(Height))%5==0) continue;
                const int32 Lit=I%3 ? Pearl : Lamp;
                Shape(Lit,Window,{2.,Width*(I%4 ? .2 : .39),1.6});
                // Staggered windows wrap the district, including its far side.
                Shape(I%4 ? Lit : Amber,Base+FVector(Width*.2,S*Width*.505,13.+6.*I),{Width*.27,3.,1.5});
                if (I%2)
                    Shape(Ice,Base+FVector(Width*.625,0.,12.+6.*I),{5.,Width*.41,1.5});
            }
            if (Height>245.)
            {
                Segment(Alloy,Tip,Tip+FVector(0.,0.,66.),7.);
                const double Blink=FMath::Square(FMath::Square(FMath::Cos(Seconds*2.4)));
                Shape(Amber,Tip+FVector(0.,0.,67.),FVector(10.+6.*Blink));
                const FVector Gallery=Tip-FVector(0.,0.,55.);
                Shape(Alloy,Gallery,{Width*1.47,Width*1.21,8.});
                Shape(Dark,Gallery+FVector(0.,0.,11.),{Width*1.33,Width*1.13,13.});
                Shape(Pearl,Tip+FVector(0.,0.,5.),{Width*.67,Width*.54,2.});
                // The elevator runs on the outside of the main shaft.
                const FVector Car=Base+FVector(-Width*.69,S*Width*.34,25.+(Height-105.)*(.5+.5*FMath::Sin(Seconds*.46+S)));
                Shape(Dark,Car,{23.,30.,35.});
                Shape(Mint,Car-FVector(12.,0.,4.),{5.,25.,7.});
            }
        };
        const FVector Root(97.,S*655.,-97.);
        Shape(Dark,Root,{434.,188.,86.});
        for (int32 I=0; I<6; ++I)
        {
            const FVector Apron=Root+FVector(-174.+69.*I,S*92.,-9.);
            Shape(Alloy,Apron,{13.,18.,83.});
            Shape(I%3 ? Ice : Amber,Apron+FVector(27.,S*4.,11.),{33.,9.,7.});
            Shape(Dark,Apron+FVector(26.,-11.*S,-43.),{38.,27.,23.});
        }
        for (int32 I=0; I<6; ++I)
        {
            const FVector Base=Root+FVector(-158.+I*63.,I%2 ? 45.*S : -32.*S,38.);
            Spire(Base,Stream.FRandRange(98.f,227.f),54.,I%3 ? Ice : Amber);
        }
        Spire(Root+FVector(76.,8.*S,45.),302.+51.*City,89.,Mint);
        if (City>=2)
        {
            Spire(Root+FVector(-49.,67.*S,42.),278.,68.,Blue);
            Spire(Root+FVector(-102.,-58.*S,40.),238.,54.,Amber);
        }
        if (City==3) Spire(Root+FVector(173.,65.*S,44.),409.,66.,Mint);

        // Braced derrick reaching out to the space between the two districts.
        const FVector Foot(-148.,S*606.,-71.);
        const FVector Crane=Foot+FVector(0.,0.,187.);
        const FVector Boom=Crane+FVector(0.,-165.*S,0.);
        Shape(Dark,Foot,{92.,115.,61.});
        for (double X : {-1.,1.})
        {
            const FVector Anchor=Foot+FVector(34.*X,0.,21.);
            Segment(Alloy,Anchor,Crane,14.);
            Segment(Dark,Anchor,Anchor-FVector(0.,55.*S,42.),20.);
        }
        Segment(Dark,Crane+FVector(0.,63.*S,0.),Boom,18.);
        Segment(Alloy,Crane,Crane+FVector(0.,0.,68.),9.);
        Segment(Alloy,Crane+FVector(0.,0.,68.),Boom,6.);
        Segment(Alloy,Crane+FVector(0.,0.,68.),Crane+FVector(0.,63.*S,0.),6.);
        Shape(Dark,Crane+FVector(0.,55.*S,0.),{47.,39.,53.});
        Shape(Amber,Boom,FVector(15.));
        const FVector Winch=FMath::Lerp(Crane,Boom,.68+.24*FMath::Sin(Seconds*.37+S));
        const FVector Hook=Winch-FVector(0.,0.,51.+31.*FMath::Cos(Seconds*.63+S));
        Shape(Alloy,Winch,FVector(25.));
        Segment(Dark,Winch,Hook,4.);
        Shape(Amber,Hook,{17.,17.,10.});

        // A tracking shaft carries both banks of ribbed collectors. Dividing
        // them into separate cassettes keeps slivers of space visible between.
        const FVector Pivot(598.,S*525.,-54.);
        const FVector End=Pivot+FVector(0.,S*524.,0.);
        Segment(Dark,Radial(S*.55,575.,-103.),Pivot,32.);
        Segment(Alloy,Root+FVector(203.,32.*S,0.),Pivot+FVector(0.,198.*S,0.),20.);
        Segment(Alloy,Pivot,End,14.);
        Shape(Amber,End,FVector(16.));
        const FQuat Roll(FVector::RightVector,.67+.21*FMath::Sin(Seconds*.09));
        for (int32 I=0; I<5; ++I)
        {
            const FVector Hinge=Pivot+FVector(0.,(53.+102.*I)*S,0.);
            Shape(Alloy,Hinge,{27.,92.,19.},Roll);
            for (double X : {-1.,1.})
            {
                const FVector Wing=Hinge+Roll.RotateVector({X*64.,0.,0.});
                Shape(Dark,Wing,{104.,96.,7.},Roll);
                Shape(Canopy,Wing,{99.,91.,12.},Roll);
                Shape(Alloy,Wing+Roll.RotateVector({X*50.,0.,0.}),{4.,97.,11.},Roll);
                Shape(Ice,Wing+FVector(0.,42.*S,0.),{94.,3.,9.},Roll);
                Shape(Alloy,Wing,{5.,95.,13.},Roll);
                Shape(Alloy,Wing+Roll.RotateVector({30.*X,0.,0.}),{3.,95.,11.},Roll);
                Shape(Alloy,Wing-Roll.RotateVector({30.*X,0.,0.}),{3.,95.,11.},Roll);
            }
        }

    }

    DrawCity(City,Seconds);
    DrawPier(Seconds,Yard && (Yard->Recovered & ~Yard->Installed)!=0);
    // Keep the full-size docked hulls well clear of the traffic ring. The
    // outer arms and cradles extend only as far as the largest reserve.
    for (int32 Index=0; Index<Reserves.Num(); ++Index)
    {
        const int32 Rank=Reserves[Index];
        const double Length=AquilaDockArt::HullLength(Rank);
        const FVector Berth(1340.+Index*540.,0.,-110.);
        const FVector Joint=Index==0 ? FVector(575.,0.,-103.) : Berth-FVector(540.,0.,0.);
        Segment(Slate,Joint,Berth,64.);
        Segment(Steel,Joint+FVector(0.,0.,-110.),Berth,22.);
        for (double Rail : {-1.,1.})
        {
            const FVector Deck=Berth+FVector(Rail*Length*.139,0.,0.);
            Shape(Steel,Deck,{17.,Length*1.17,34.});
            Shape(Pearl,Deck+FVector(0.,0.,17.),{2.,Length*1.17,1.});
            for (int32 I=-3;I<=3;++I)
            {
                const FVector Pad=Berth+FVector(0.,I*Length*.17,0.);
                Segment(Slate,Pad,Pad+FVector(Rail*Length*.2,0.,0.),26.);
                Shape(Amber,Pad+FVector(Rail*Length*.19,0.,15.),{3.,6.,5.});
            }
        }
        DrawHull(Rank,Berth+FVector(0.,0.,Length*.224+30.),FRotator(0.,90.,0.).Quaternion(),Length,true);
    }
    // Separate taxi lanes leave the crane hooks and reserve ships clear.
    for (int32 I=0; I<2+City; ++I)
    {
        const double S=I%2 ? -1. : 1.;
        const double A=Seconds*(I%2 ? -.053 : .069)+I*2.39996;
        const double R=I%2 ? 384. : 304.;
        const FVector Cab=Radial(A,R,29.+8.*FMath::Sin(A*3.));
        const FQuat Turn(FVector::UpVector,A+S*UE_PI*.5);
        Shape(Steel,Cab,{18.,8.,6.},Turn);
        Shape(Alloy,Cab+Turn.RotateVector({-2.,0.,3.}),{11.,9.,4.},Turn);
        Shape(Canopy,Cab+Turn.RotateVector({5.,0.,2.}),{7.,8.,6.},Turn);
        Shape(Pearl,Cab+Turn.GetForwardVector()*9.,{1.,4.,1.},Turn);
        for (double Side : {-1.,1.})
        {
            Shape(Dark,Cab+Turn.RotateVector({-4.,Side*5.,0.}),{11.,3.,5.},Turn);
            Shape(I%2 ? Mint : Amber,Cab+Turn.RotateVector({-10.,Side*5.,0.}),{3.,2.,2.},Turn);
        }
    }
    if (Ready)
    {
        const FQuat Aim=AquilaDockArt::Attitude(Tier).Quaternion();
        const FVector Hero=AquilaDockArt::Anchor(Tier);
        const double Length=AquilaDockArt::HullLength(Tier);
        DrawHull(Tier,Hero,Aim,Length,true);
        if (!Tier) DrawCutterKit(Yard->Kit(Yard->Berths[0][0]),Hero,Aim,false);
        // Only the full-size home ship gets inspection detail. Keep the
        // original research hull, distant silhouettes and combat art intact.
        if (Tier<3)
        {
            const double Scale=Length/1000.;
            auto Plate=[&](int32 Kind,FVector Offset,FVector Size,double Yaw=0.)
            {
                Shape(Kind,Hero+Aim.RotateVector(Offset*Scale),Size*Scale,
                      Aim*FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw)));
            };
            const FVector Bridge=Tier==0 ? FVector(98.,0.,93.) :
                Tier==1 ? FVector(7.,0.,76.) : FVector(-161.,0.,158.);
            Plate(Alloy,Bridge+FVector(-6.,0.,39.),{74.,73.,9.});
            Plate(Dark,Bridge+FVector(-32.,0.,53.),{18.,31.,24.});
            Plate(Amber,Bridge+FVector(-32.,0.,67.),{9.,19.,6.});
            for (double S : {-1.,1.})
            {
                Plate(Dark,Bridge+FVector(0.,65.*S,0.),{102.,11.,23.});
                for (int32 J=0; J<4; ++J)
                    Plate(J==0 ? White : Mint,Bridge+FVector(36.-24.*J,71.*S,3.),{16.,6.,9.});
                // A recessed strip of regularly spaced portholes on both sides.
                const double Width=Tier==0 ? 151. : Tier==1 ? 132. : 194.;
                const double X0=Tier==0 ? 80. : Tier==1 ? -75. : -210.;
                Plate(Slate,{X0,S*(Width-7.),14.},{195.,26.,23.});
                for (int32 J=0;J<12;++J)
                {
                    const double X=X0-83.+J*15.;
                    if (J%4!=1) Plate(J%3 ? Pearl : Lamp,{X,S*(Width+6.),14.},{7.,1.7,5.});
                }
                if (Tier==1)
                {
                    for (int32 J=0;J<6;++J)
                        Plate(Steel,{-372.+19.*J,266.*S,58.},{8.,54.,21.},-18.*S);
                    Plate(Slate,{-264.,S*233.,65.},{82.,48.,22.},-21.*S);
                    Plate(S>0. ? Mint : Scarlet,{-365.,311.*S,39.},{9.,8.,10.});
                }
                if (!Tier)
                {
                    // Cooling louvers on the cutter's wide salvage engines.
                    Plate(Dark,{-270.,260.*S,8.},{188.,26.,53.},-S*6.);
                    for (int32 I=0; I<5; ++I)
                        Plate(Alloy,{-336.+32.*I,S*(280.-3.*I),8.},{19.,21.,43.},S*19.);
                    Plate(Blue,{-268.,272.*S,-16.},{165.,9.,8.},-S*6.);
                    Plate(Amber,{-175.,254.*S,8.},{18.,24.,48.},-S*6.);
                    Plate(Dark,{144.,189.*S,18.},{174.,24.,17.},-S*7.);
                    for (int32 I=0; I<3; ++I)
                        Plate(Ice,{91.+44.*I,S*(209.-5.*I),18.},{33.,9.,8.},-S*7.);
                    Plate(Dark,{-97.,74.*S,89.},{93.,36.,19.});
                    Plate(Amber,{-96.,74.*S,99.},{62.,8.,5.});
                    Plate(Dark,{353.,46.*S,56.},{84.,25.,24.},-S*12.);
                    Plate(White,{397.,37.*S,56.},{8.,22.,13.},-S*12.);
                }
                else if (Tier==1)
                {
                    Plate(Dark,{-307.,321.*S,19.},{153.,26.,32.},-S*20.);
                    Plate(Blue,{-314.,333.*S,20.},{128.,11.,12.},-S*20.);
                    Plate(Amber,{-269.,317.*S,20.},{11.,13.,26.},-S*20.);
                    Plate(Dark,{40.,152.*S,0.},{149.,16.,29.},-S*13.);
                    for (int32 I=0; I<4; ++I)
                        Plate(Ice,{-17.+36.*I,S*(174.-8.*I),1.},{24.,9.,9.},-S*13.);
                }
                else
                {
                    Plate(Dark,{-261.,295.*S,15.},{206.,26.,62.});
                    Plate(Amber,{-261.,309.*S,45.},{187.,6.,9.});
                    for (int32 I=0; I<5; ++I)
                        Plate(Ice,{-339.+39.*I,309.*S,25.},{26.,8.,13.});
                    Plate(Dark,{82.,259.*S,3.},{159.,26.,34.},-S*10.);
                    Plate(Blue,{82.,274.*S,3.},{124.,9.,10.},-S*10.);
                }
            }
        }
    }
    FinishFrame();
}
