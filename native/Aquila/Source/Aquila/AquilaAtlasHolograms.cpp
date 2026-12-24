#include "AquilaAtlas.h"
#include "AquilaExchange.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "AquilaShoreRepairs.h"
#include "AquilaTune.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace AquilaProjection
{
    // Each column contains a ramp from deep shadow to overbright rim.
    // The second coordinate follows height, so light sweeps across moving geometry.
    static UTexture2D* Spectrum()
    {
        constexpr int32 W=768,H=1024;
        TArray64<uint8> Pixels;
        Pixels.SetNumUninitialized(W*H*4);
        const FLinearColor Hues[]={{.024f,.62f,1.f},{1.f,.334f,.062f},{.54f,.21f,1.f}};
        for (int32 I=0;I<W;++I) for (int32 J=0;J<H;++J)
        {
            const float X=(I%256)/255.f;
            const float Scan=.73f+.27f*FMath::Cos(J*UE_TWO_PI/9.f);
            const float Line=J%9==0 ? .092f : 0.f;
            FLinearColor C=Hues[I/256]*(.018f+X*X*1.36f);
            C+=FLinearColor(.004f,.007f,.026f);
            C=FMath::Lerp(C,FLinearColor::White,FMath::SmoothStep(.70f,1.f,X)*.91f);
            C=C*Scan+Hues[I/256]*Line;
            C.A=(.30f+.50f*Scan+.11f*FMath::SmoothStep(.53f,.64f,J/float(H)))*
                FMath::SmoothStep(.08f,.35f,J/float(H));
            const FColor Pixel=C.ToFColor(true);
            const int32 K=4*(J*W+I);
            Pixels[K]=Pixel.B; Pixels[K+1]=Pixel.G; Pixels[K+2]=Pixel.R; Pixels[K+3]=Pixel.A;
        }
        auto* Map=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels);
        Map->SRGB=true;
        Map->AddressX=TA_Clamp;
        Map->AddressY=TA_Clamp;
        Map->Filter=TF_Bilinear;
        Map->UpdateResource();
        return Map;
    }

    // Positively oriented frames, with local X towards the other speaker.
    struct FModel
    {
        TArray<FVector> V,N;
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        FVector Origin=FVector::ZeroVector;
        FQuat Pose=FQuat::Identity;
        FVector Camera;
        double T=0.;
        double Intensity=1.;
        int32 Hue=0;
        void Point(FVector P,FVector Normal,double Value)
        {
            const FVector Vertex=Origin+Pose.RotateVector(P);
            const FVector Face=Pose.RotateVector(Normal);
            const double Facing=FMath::Abs(Face.Dot((Camera-Vertex).GetSafeNormal()));
            const double Light=FMath::Max(0.,Face.Dot(FVector(-.67,Hue ? -.38 : .38,.63)));
            const double Rim=FMath::Pow(1.-Facing,3.);
            double U=Value<0. ? -Value : Value*(.68+.55*Light)+Rim*.73;
            if (Value>=0.) U+=.13*FMath::Pow(.5+.5*FMath::Cos(Vertex.Z*.086-T*2.1),20.);
            V.Add(Vertex);
            N.Add((Camera-Vertex).GetSafeNormal());
            UV.Add({(Hue*256+2.+251.*FMath::Clamp(U*Intensity,0.,1.))/768.,(Vertex.Z+136.)/252.});
        }
        struct FFace { double Depth; int32 A,B,C; };
        TArray<FFace> Faces;
        void Triangle(int32 A,int32 B,int32 C)
        {
            // This translucent material has no depth writes. Cull rear faces and draw far facets first.
            if ((V[B]-V[A]).Cross(V[C]-V[A]).Dot(Camera-V[A])>=0.) return;
            Faces.Add({(V[A]+V[B]+V[C]-Camera*3.).SizeSquared(),A,B,C});
        }
        void SortFaces()
        {
            Faces.Sort([](const FFace& A,const FFace& B){return A.Depth>B.Depth;});
            Indices.Reserve(Faces.Num()*3);
            for (const auto& Face:Faces) Indices.Append({Face.A,Face.B,Face.C});
        }
        void Join(int32 Count,int32 From)
        {
            const int32 K=V.Num()-1;
            if (K-From<=Count || (K-From)%(Count+1)==0) return;
            const int32 A=K-Count-1;
            Triangle(A-1,K-1,K);
            Triangle(A-1,K,A);
        }
        struct FBand { double Z,X,Y,Offset=0.,Sweep=0.; };
        void Shell(std::initializer_list<FBand> Rings,double Shade,int32 Steps=40)
        {
            const int32 Base=V.Num();
            const FBand* Row=Rings.begin();
            for (int32 J=0;J<int32(Rings.size());++J)
            {
                const auto& B=Row[J];
                const auto& L=Row[FMath::Max(0,J-1)];
                const auto& H=Row[FMath::Min(int32(Rings.size())-1,J+1)];
                for (int32 I=0;I<=Steps;++I)
                {
                    const double A=I*UE_TWO_PI/Steps, X=FMath::Cos(A),Y=FMath::Sin(A);
                    const FVector P(B.X*X+B.Offset,B.Y*Y,B.Z+B.Sweep*X);
                    const FVector Side(-B.X*Y,B.Y*X,-B.Sweep*Y);
                    const FVector Rise((H.X-L.X)*X+H.Offset-L.Offset,(H.Y-L.Y)*Y,H.Z-L.Z+(H.Sweep-L.Sweep)*X);
                    Point(P,Side.Cross(Rise).GetSafeNormal(),Shade);
                    Join(Steps,Base);
                }
            }
        }
        void Oval(FVector C,FVector R,double Value,double Tilt=0.,int32 Steps=16)
        {
            const int32 Base=V.Num(),Rows=Steps/2;
            const FQuat Q(FVector::ForwardVector,Tilt);
            for (int32 J=0;J<=Rows;++J)
            {
                const double Z=(J/double(Rows)-.5)*UE_DOUBLE_PI;
                for (int32 I=0;I<=Steps;++I)
                {
                    const double A=I*UE_TWO_PI/Steps;
                    const FVector D(FMath::Cos(A)*FMath::Cos(Z),FMath::Sin(A)*FMath::Cos(Z),FMath::Sin(Z));
                    Point(C+Q.RotateVector(R*D),Q.RotateVector((D/R).GetSafeNormal()),Value);
                    Join(Steps,Base);
                }
            }
        }
        // Tapered raised tracery, gill filaments, fingers and braids.
        void Thread(FVector A,FVector B,double R,double End,double Value)
        {
            FVector X,Y;
            const FVector Z=(B-A).GetSafeNormal();
            Z.FindBestAxisVectors(X,Y);
            if (X.Cross(Y).Dot(Z)<0.) Y=-Y;
            const int32 Base=V.Num();
            for (int32 J=0;J<2;++J) for (int32 I=0;I<=6;++I)
            {
                const double Angle=UE_TWO_PI*I/6.;
                const FVector D=X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
                Point(J ? B+D*End : A+D*R,D,Value);
                Join(6,Base);
            }
        }
        void Collar(double Z,double X,double Y,double Dip,double R,double Value)
        {
            FVector Prev=FVector::ZeroVector;
            for (int32 I=0;I<=44;++I)
            {
                const double A=I*UE_TWO_PI/44.,F=FMath::Cos(A);
                const FVector P(X*F,Y*FMath::Sin(A),Z+Dip*F);
                if (I) Thread(Prev,P,R,R,Value);
                Prev=P;
            }
        }
        void Crown(bool Linked,double Speech)
        {
            // A fan of swimming fronds for the Choir. Mera has two hard, split vanes.
            for (double S:{-1.,1.})
            {
                for (int32 J=0;J<(Linked ? 3 : 9);++J)
                {
                    const double F=J/8.;
                    FVector Prev(-8.,S*13.,41.-J*2.7);
                    for (int32 I=1;I<=12;++I)
                    {
                        const double K=I/12.;
                        const double Wave=FMath::Sin(T*1.75-3.*K+J*.53)*K;
                        const FVector P=Linked ?
                            FVector(-8.-(33.-J*5.)*K,S*(13.+9.*K),41.-J*2.7+(36.-J*10.)*K) :
                            FVector(-8.-K*(23.+14.*F)+Wave*2.,S*(13.+(18.+F*10.)*K+Wave*2.2),
                                41.-J*2.7+K*(48.-F*83.)+7.*FMath::Sin(UE_DOUBLE_PI*K)+Wave*2.);
                        const double R=Linked ? 2.8-1.2*K : 1.7*(1.-K)+.21;
                        Thread(Prev,P,R+.08,R,Linked ? .38 : .53);
                        Thread(Prev+FVector(1.3,0.,0.),P+FVector(1.3,0.,0.),.34,.3,-.82);
                        if (!Linked && I>3 && I%3==2)
                        {
                            const FVector Bud=P+FVector(-3.,S*4.,2.+Wave);
                            Thread(P,Bud,.36,.14,-.62);
                            Oval(Bud,FVector(.62+Speech*.6),-.98,0.,8);
                        }
                        Prev=P;
                    }
                    Oval(Prev,FVector(Linked ? 1.8 : .98),-.98,0.,10);
                }
            }
        }

        void Helm(double Speech)
        {
            // The core has an inset optical mask and a hinged array of vocal reeds.
            Shell({{5.,5.,6.,4.},{8.,13.,11.,3.},{19.,19.,17.},{41.,21.,20.,-1.},
                {52.,18.,17.,-2.},{58.,10.,11.,-3.},{60.,.2,.2,-3.}},.38);
            Shell({{19.,20.,17.7,0.,2.},{26.,22.,20.},{37.,22.,20.6},{42.,21.,20.,0.,-2.}},.04);
            Shell({{41.,23.,21.,0.,-3.},{46.,22.,20.7,-1.,-3.},{54.,18.,17.,-2.},
                {60.,9.,9.,-3.},{61.,.2,.2,-3.}},.64);
            Collar(41.,23.2,21.2,-3.,.54,-.9);
            for (double S:{-1.,1.})
            {
                Oval({-4.,S*19.,30.},{11.,4.,14.},.16);
                Oval({-4.,S*22.,30.},{7.,2.,10.},.58);
                Oval({-4.,S*23.8,30.},{3.6,.65,5.1},-.94);
                Thread({-10.,S*20.,34.},{-26.,S*21.,67.},2.,.17,.56);
                Thread({-10.,S*19.,34.},{-22.,S*19.,52.},1.2,.2,-.89);
                Thread({16.,S*12.,23.},{11.,S*10.,7.},3.,1.4,.61);
                for (int32 J=0;J<11;++J)
                {
                    const double A=J*.1;
                    const FVector P(22.4*FMath::Cos(A),S*20.7*FMath::Sin(A),30.+A*A*3.);
                    const FVector End(22.4*FMath::Cos(A+.1),S*20.7*FMath::Sin(A+.1),30.+(A+.1)*(A+.1)*3.);
                    Thread(P,End,1.28-A*.72,1.25-A*.72,-1.);
                    if (J>=4) Thread(P+FVector(0.,0.,-3.),End+FVector(0.,0.,-3.),.27,.25,-.76);
                }
            }
            Oval({22.3,0.,30.},{1.9,3.7,3.4},-1.);
            for (int32 I=-6;I<=6;++I)
            {
                const double H=.46+(1.-FMath::Abs(I)/7.)*(1.+Speech*(3.7+1.2*FMath::Cos(4.*I+T*16.)));
                const FVector P(19.6-.114*I*I,I*1.31,15.6);
                Thread(P-FVector(0.,0.,H),P+FVector(0.,0.,H),.38,.38,-(.64+Speech*.32));
            }
        }

        void Envoy(bool Linked,double Speech,double Blink)
        {
            Crown(Linked,Speech);
            // Tapered jaw, cheek, temple, forehead and cranial dome.
            Shell({{4.-2.*Speech,3.,3.,10.},{7.-Speech,9.4,8.,6.},{14.,14.,13.,3.},
                {23.,17.,16.,1.},{30.,16.7,16.9},{37.,18.,17.8,-.2},{46.,17.5,17.,-1.},
                {55.,13.,13.,-2.},{59.,5.,5.,-3.},{60.,.1,.1,-3.}},.53);
            for (double S:{1.,-1.})
            {
                // Luminous irises track the opposite figure. Narrow the entire lid opening on a blink.
                const double Lid=1.-.94*Blink;
                Oval({14.1,S*8.4,28.2},{2.4,6.2,3.85*Lid},-.074,S*.21,24);
                Oval({15.55,S*7.4,28.4},{1.48,4.65,2.18*Lid},-.91,S*.18,24);
                Oval({16.96,S*6.5,28.5},{.73,1.54,2.02*Lid},-.025,0.,16);
                Oval({17.51,S*6.1,29.2},{.39,.5,.52*Lid},-1.,0.,10);
                const double Lift=Speech*1.36+.65*FMath::Sin(T*1.7);
                Thread({16.65,S*2.5,33.+Lift},{12.,S*13.1,36.+Lift*.37},1.24,.37,-.22);
                Thread({11.9,S*13.,35.},{1.,S*18.2,43.},.67,.12,-.95);
                for (int32 J=0;J<5;++J)
                {
                    const double A=.49+J*.135;
                    Oval({1.+17.3*FMath::Cos(A),S*16.45*FMath::Sin(A),22.-2.*FMath::Sin(J*.91)},
                        FVector(.43+.29*FMath::Cos(J*.48)),-.97,0.,8);
                }
                if (Linked)
                {
                    Oval({-2.,S*16.,30.},{8.,4.1,12.},.13);
                    Oval({-2.,S*19.,30.},{6.,2.,8.},.65);
                    Thread({-1.,S*20.7,24.},{-1.,S*20.7,36.},.88,.88,-1.);
                    Thread({4.,S*18.,28.},{13.,S*12.,16.},1.01,.8,-.91);
                    Thread({13.,S*12.,16.},{13.,S*7.,8.},.8,.3,-.9);
                }
                else
                {
                    Thread({-1.,S*14.,28.},{-9.,S*27.,39.},4.5,.18,.74);
                    for (int32 J=0;J<3;++J)
                    {
                        const FVector A(-2.,S*(16.+J*1.5),22.+J*2.);
                        const FVector B=A+FVector(-1.,S*(3.+FMath::Sin(T*1.6+J)),J*4.-23.);
                        Thread(A,B,.39,.18,-.89);
                        Oval(B,{.82,.82,1.8},-.92,0.,10);
                    }
                }
            }
            Oval({16.82,0.,22.9},{2.43,2.26,4.9},.57);
            const double Jaw=.42+Speech*2.02;
            Oval({17.03,0.,14.85-Jaw*.6},{1.02,5.32-Speech,Jaw},-.07,0.,20);
            for (double S:{-1.,1.})
            {
                const FVector Lip(17.44,S*2.65,14.72-1.27*Jaw);
                Thread({17.9,0.,14.85+.44*Jaw},{16.1,S*5.5,15.2},.56,.13,-.64);
                Thread({17.82,0.,14.73-1.59*Jaw},Lip,.71,.52,-.86);
                Thread(Lip,{16.1,S*5.5,15.2},.52,.12,-.76);
            }
            Shell({{43.,19.,18.8,-.7,1.4},{50.,18.5,18.,-1.},{59.,14.,13.5,-3.},
                {64.,6.,6.,-5.},{65.,.1,.1,-6.}},Linked ? .22 : .41);
            for (int32 J=-4;J<=4;++J)
            {
                const double A=.33*J;
                const FVector P(-1.+19.4*FMath::Cos(A),19.1*FMath::Sin(A),46.+2.*FMath::Abs(J));
                const FVector Q(-11.,J*3.,65.+13.*FMath::Cos(A));
                Thread(P,Q,1.85,.1,.76);
                Thread(P+FVector(1.36,0.,0.),Q,.58,.11,-.96);
            }
            Oval({17.84,0.,42.},{1.55,2.21,4.3},-.98);
        }

        // The wrist follows the spoken phrase. Bend the elbow below and outside
        // the chest instead of stretching the forearm as the palm reaches out.
        static FVector ArmJoint(FVector Shoulder,FVector& Wrist,double Near)
        {
            constexpr double Upper=30.,Lower=34.;
            const FVector Along=(Wrist-Shoulder).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
            const double Reach=FMath::Clamp((Wrist-Shoulder).Size(),Lower-Upper+.01,Lower+Upper-.01);
            Wrist=Shoulder+Along*Reach;
            const FVector Pole(0.,Near*.38,-1.);
            const FVector Bend=(Pole-Along*Pole.Dot(Along)).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
            const double Run=(Upper*Upper-Lower*Lower+Reach*Reach)/(2.*Reach);
            return Shoulder+Along*Run+Bend*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Run*Run));
        }

        void Speaker(bool Core,bool Linked,double Speech,double Gesture,double Blink,double Listening)
        {
            Hue=Core ? 0 : Linked ? 2 : 1;
            Intensity=1.-AquilaTune::Get(AquilaTune::CallListenerDim)*.01*Listening;
            const double Side=Core ? -1. : 1.;
            const double Breathe=FMath::Sin(1.72*T+Side);
            Origin={0.,Side*96.,4.+2.8*Breathe};
            Pose=FRotator(0.,-Side*(119.+2.*Breathe),0.).Quaternion();
            // A projected mantle dissolves downwards into separate trails.
            for (int32 J=0;J<64;++J)
            {
                const double A=J*UE_TWO_PI/64.,L=18.+16.*FMath::Sin(J*4.72+T*.7);
                const FVector P(17.*FMath::Cos(A),26.*FMath::Sin(A),-65.);
                Thread(P,P*.52+FVector(0.,0.,-47.-L),.62,.026,J%5 ? -.38 : -.71);
            }
            Shell({{-74.,9.,16.},{-62.,19.,29.},{-39.,22.,41.},{-28.,21.,51.,0.,-3.},
                   {-18.,16.,42.},{-13.,13.,20.},{-8.,9.,10.}},Core ? .22 : .34);
            for (double S:{-1.,1.})
            {
                Oval({0.,S*39.,-32.},{18.,15.,16.},Core ? .41 : .46,0.,24);
                for (int32 J=0;J<4;++J)
                    Thread({10.,S*(23.-J),-15.+J},{13.,S*(49.+2.*J),-40.+J*5.},
                        2.12-.32*J,.33,J==3 ? -.92 : .46);
                Thread({17.,S*33.,-33.},{21.,S*5.,-64.},1.1,.38,-.85);
                Thread({19.,S*23.,-44.},{15.,S*7.,-71.},.41,.17,-.77);
            }
            Shell({{-21.,12.,13.},{-8.,10.,10.},{11.,9.2,9.},{24.,12.,13.}},.22);
            for (int32 J=0;J<5;++J) Collar(-4.-J*3.7,13.+J*3.,14.+J*4.,-2.-J*3.,J==4 ? 1.2 : .56,J%2 ? -.63 : -.87);
            for (int32 I=0;I<3;++I) Oval({22.,0.,-40.-I*5.},{1.,2.7-I*.62,2.4-I*.5},-.94);
            // The near arm opens an articulated palm on a phrase, then folds towards the chest.
            const double Near=-Side;
            const FVector FarElbow(12.,-Near*38.,-61.);
            Thread({0.,-Near*41.,-34.},FarElbow,11.,8.,.37);
            Oval(FarElbow,{8.1,8.2,8.1},.28);
            Thread(FarElbow,{23.,-Near*11.,-57.},7.,4.,.43);
            Oval({22.,-Near*7.,-56.},{4.,9.3,4.},.61,Near*.33);
            const FVector Shoulder(0.,Near*41.,-35.);
            FVector Hand(34.+Gesture*22.,Near*(26.+Gesture*3.),-39.+Gesture*31.);
            const FVector Elbow=ArmJoint(Shoulder,Hand,Near);
            Thread(Shoulder,Elbow,11.,8.,.41);
            Oval(Elbow,{8.1,8.2,8.1},.28);
            Thread(Elbow,Hand,8.,4.3,.55);
            Thread(Elbow+FVector(0.,Near*7.,0.),Hand+FVector(0.,Near*4.1,0.),.91,.42,-.9);
            Oval(Hand,{8.,5.8,3.6},.61,Near*.46);
            for (int32 J=-2;J<=2;++J)
            {
                const FVector Knuckle=Hand+FVector(4.,2.*J,J*.5);
                const FVector Joint=Knuckle+FVector(6.4-.5*J*J,J*(.4+.28*Gesture),2.+J*.45+Gesture);
                const FVector Tip=Joint+FVector(6.-.64*J*J,.34*J,3.-1.85*Gesture);
                Thread(Knuckle,Joint,1.19,.94,.71);
                Thread(Joint,Tip,.98,.48,.8);
            }
            Pose=Pose*FRotator(1.6*Breathe+Gesture*3.2-1.4,Side*(4.*FMath::Cos(T*.87+Side)+Gesture*4.),Breathe*2.).Quaternion();
            if (Core) Helm(Speech); else Envoy(Linked,Speech,Blink);
            FRandomStream R(Core ? 253 : 940);
            for (int32 I=0;I<143;++I)
            {
                const double A=R.FRand()*UE_TWO_PI, D=R.FRandRange(37.f,64.f);
                const double Z=FMath::Frac(R.FRand()+T*.053)*163.-97.;
                const double W=R.FRandRange(.06f,.32f);
                const FVector P(D*FMath::Cos(A),D*FMath::Sin(A),Z);
                Thread(P,P+FVector(0.,0.,W*R.FRandRange(2.f,14.f)),W,.02,-.82);
            }
        }
    };
}

void AAquilaAtlas::DrawContact()
{
    using namespace AquilaProjection;
    if (!Exchange || !Stage) return;
    const auto& Scene=*Exchange;
    const bool Still=AquilaInspection::ReducedMotion();
    const double TimeIn=Scene.Elapsed;
    const double ReplyAt=Scene.Sound.Reply, End=Scene.Sound.Length();
    const double Reply=TimeIn-ReplyAt;
    const double Response=AquilaTune::Get(AquilaTune::CallFace)*.01;
    const double Energy=FMath::Min(1.,Scene.Sound.Energy(TimeIn)*(Still ? FMath::Min(1.,Response) : Response));
    const double Clock=Still ? 0. : ChannelTime;
    const auto& Site=Yard.Battle.World;
    const bool Built=Yard.Restored(Site) && Yard.Helped(Site);
    const bool ShowShore=Call==ECall::Restoring ||
        (Call==ECall::Greeting && !Yard.Battle.bSharedMine && (Yard.CanRebuild() || Built));
    // Keep the core screen left. Hold a two-shot for introductions and the agreement.
    // A matched pair of closer views lets the listener hear the price before deciding.
    Eye={-505.+27.*FMath::SmoothStep(0.,6.,Clock),0.,42.};
    FVector Target(0.,0.,-4.);
    if (Call==ECall::Restoring && !Still)
    {
        const double Push=FMath::SmoothStep(.3,3.5,TimeIn)*(1.-FMath::SmoothStep(7.,10.,TimeIn));
        Eye=FMath::Lerp(Eye,FVector(-247.,-43.,65.),Push);
        Target=FMath::Lerp(Target,FVector(-47.,0.,-11.),Push);
    }
    const bool Close=HearingTerms() && !Still && Scene.bStarted && TimeIn<End+.27;
    if (Close)
    {
        const double Side=Reply>=-AquilaTune::Get(AquilaTune::CallCutLead)*.001 ? 1. : -1.;
        const double Push=FMath::SmoothStep(0.,4.,Side>0. ? Reply : TimeIn);
        Eye={-244.+9.*Push,-Side*145.,49.};
        Target={0.,Side*93.,18.};
    }
    Look=(Target-Eye).Rotation();
    Stage->StartFrame(Site,Time,Eye);
    Stage->DrawHorizon(Eye,Site);
    if (ShowShore)
    {
        const double Progress=!Built ? 0. : Still || Call!=ECall::Restoring ? 1. :
            FMath::SmoothStep(.6,7.8,TimeIn);
        const FQuat Model=FRotator(0.,-12.,0.).Quaternion();
        auto Project=[&](int32 Paint,FVector P,FVector Size,FQuat Q)
        {
            Stage->Shape(Paint,FVector(-47.,0.,-34.)+Model.RotateVector(P*1.48),Size*1.48,Model*Q);
        };
        AquilaShoreArt::Waterfront(Project,Site.LinkedEnvoy(),Progress,Clock);
    }
    Stage->FinishFrame();
    if (!Projections)
    {
        Projections=NewObject<UProceduralMeshComponent>(this);
        Projections->SetupAttachment(RootComponent);
        Projections->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Projections->SetGenerateOverlapEvents(false);
        Projections->SetCastShadow(false);
        Projections->SetCanEverAffectNavigation(false);
        Projections->SetTranslucentSortPriority(2);
        auto* Glass=UMaterialInstanceDynamic::Create(Projector,this);
        Glass->SetTextureParameterValue(TEXT("SlateUI"),Spectrum());
        Glass->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
        Glass->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(2.1f,2.06f,2.21f,.91f));
        Projections->SetMaterial(0,Glass);
        Projections->RegisterComponent();
    }
    FModel Mesh;
    Mesh.Camera=Eye;
    Mesh.T=Clock;
    const double Blink=Still ? 0. : FMath::Max(0.,1.-FMath::Abs(FMath::Fmod(Clock+.52,3.89)-2.1)*9.);
    // Both figures use the same recording clock, including calls where the
    // delegate speaks first. The reply starts lifting in the gap between lines.
    const double Lead=AquilaTune::Get(AquilaTune::CallGestureLead)*.001;
    const double Tail=AquilaTune::Get(AquilaTune::CallGestureSettle)*.001;
    const double ReachScale=AquilaTune::Get(AquilaTune::CallGestureSize)*.01;
    auto Gesture=[&](double At,double Duration)
    {
        if (Still || Duration<=0.) return 0.;
        const double Prepare=Lead>0. ? FMath::SmoothStep(-Lead,.03,At)*(1.-FMath::SmoothStep(.03,.31,At)) : 0.;
        const double Open=FMath::SmoothStep(.03,.83,At)*(1.-FMath::SmoothStep(Duration-.64,Duration+.12,At));
        const double Rebound=Duration+Tail*.425;
        const double Settle=Tail>0. ? FMath::SmoothStep(Duration,Rebound,At)*(1.-FMath::SmoothStep(Rebound,Duration+Tail,At)) : 0.;
        return ReachScale*(Open-.085*Prepare-.052*Settle);
    };
    const bool CoreSpeaking=(Reply<0.)!=Scene.bDelegateFirst;
    const double First=Gesture(TimeIn,ReplyAt),Second=Gesture(Reply,End-ReplyAt);
    const double Turn=FMath::SmoothStep(-.25,.02,Reply);
    const double Live=Still || End<=0. ? 0. : FMath::SmoothStep(0.,.2,TimeIn)*(1.-FMath::SmoothStep(End-.24,End+.1,TimeIn));
    const double Delegate=Scene.bDelegateFirst ? 1.-Turn : Turn;
    Mesh.Speaker(true,false,CoreSpeaking ? Energy : 0.,Scene.bDelegateFirst ? Second : First,0.,Live*Delegate);
    Mesh.Speaker(false,Site.LinkedEnvoy(),CoreSpeaking ? 0. : Energy,Scene.bDelegateFirst ? First : Second,Blink,Live*(1.-Delegate));
    Mesh.SortFaces();
    Projections->CreateMeshSection(0,Mesh.V,Mesh.Indices,Mesh.N,Mesh.UV,{},{},false);
    Projections->SetVisibility(true);
}
