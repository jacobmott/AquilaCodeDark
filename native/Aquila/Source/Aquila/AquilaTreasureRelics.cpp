#include "AquilaTreasureRoom.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include <initializer_list>

namespace AquilaRelics
{
// Each cross section describes the height, radius, finish of the incoming
// bevel and twist in radians. Dimensions below are in metres at full size.
struct FSection
{
    double Z, Radius;
    int32 Finish=0;
    double Twist=0.;
};

struct FFacets
{
    TArray<FVector> Vertices, Normals;
    TArray<int32> Indices;

    void Triangle(FVector A,FVector B,FVector C)
    {
        // Work in centimetres so the narrow metal bevels survive the normal tolerance.
        A*=100.; B*=100.; C*=100.;
        const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
        if (N.IsZero()) return;
        const int32 I=Vertices.Num();
        Vertices.Append({A,B,C});
        Normals.Append({N,N,N});
        Indices.Append({I,I+2,I+1});
    }
};

struct FStone
{
    FFacets Faces[10];

    static FVector Radial(double Angle) { return {FMath::Cos(Angle),FMath::Sin(Angle),0.}; }

    void Cut(FVector Base,FVector Axis,int32 Count,std::initializer_list<FSection> Path)
    {
        const FQuat Turn=FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal());
        auto Point=[&](const FSection& Ring,int32 I)
        {
            const double A=Ring.Twist+UE_DOUBLE_TWO_PI*I/Count;
            return Base+Turn.RotateVector(Radial(A)*Ring.Radius+FVector(0.,0.,Ring.Z));
        };
        // Bands of reflected light run across several adjacent faces. Break
        // those reflections at the triangular cuts of a gem's crown.
        auto Shade=[](int32 Finish,int32 I)
        {
            constexpr int32 Stripe[]={0,1,1,-1,0,-1,1,0,-1,-1,0,1,0};
            if (Finish==2 || Finish==4 || Finish==8) return Finish+Stripe[I%13];
            return Finish;
        };
        const FSection* Last=Path.begin();
        for (const FSection* Next=Last+1; Next!=Path.end(); Last=Next++)
        {
            for (int32 I=0;I<Count;++I)
            {
                const FVector A=Point(*Last,I),B=Point(*Last,I+1);
                const FVector C=Point(*Next,I+1),D=Point(*Next,I);
                const int32 J=I+int32(Next-Path.begin());
                Faces[Shade(Next->Finish,J)].Triangle(A,B,C);
                Faces[Shade(Next->Finish,J+(Next->Twist!=Last->Twist ? 4 : 0))].Triangle(A,C,D);
            }
        }
    }

    void Band(FVector Center,FVector Axis,double Radius,double Half,int32 Finish)
    {
        Cut(Center,Axis,24,{{-Half,Radius-Half},{-Half,Radius,7},{-.5*Half,Radius+Half,8},
            {0.,Radius+Half,Finish},{.42*Half,Radius+Half,Finish},{Half,Radius,9},
            {Half,Radius-Half,8},{-Half,Radius-Half,7}});
    }

    void Gem(FVector Root,FVector Tip,double Radius,int32 Sides=6)
    {
        const double H=(Tip-Root).Size();
        Cut(Root,Tip-Root,Sides,{{0.,0.},{H*.16,.82*Radius,2,.21},{H*.32,Radius,4},
            {H*.68,.94*Radius,2},{H*.77,.86*Radius,4,.15},{H*.99,.075*Radius,4,.48},
            {H,0.,6}});
    }

    void Bundle(bool Pair)
    {
        // Tilt the cut ends towards the deck entrance. This orthonormal frame also
        // keeps both retaining bands tangent to the trunks.
        const FVector Along=FVector(.48,.87,.12).GetSafeNormal();
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Along).GetSafeNormal();
        const FVector Up=FVector::CrossProduct(Along,Across);
        const FVector Logs[]={Across*.176-Up*.12,Up*.185,-Across*.176-Up*.12};
        auto Spoke=[&](double A) { return Across*FMath::Cos(A)+Up*FMath::Sin(A); };
        auto Quad=[&](int32 Finish,FVector A,FVector B,FVector C,FVector D)
        {
            Faces[Finish].Triangle(A,B,C);
            Faces[Finish].Triangle(A,C,D);
        };
        for (int32 N=0;N<3;++N)
        {
            if (Pair && N==1) continue;
            const double Half=.689+.023*N;
            const FVector Center=Logs[N]+Along*(.026-.031*N);
            // Raised, slightly twisted lengths of bark. The cut shares the exact
            // outline of the final strip, with the growth rings offset from its pith.
            auto Edge=[&](int32 I,double T,double Radius)
            {
                const double A=I*UE_DOUBLE_TWO_PI/32.+.63*N+.085*T;
                const double Ridge=.012*FMath::Sin(11.*A+N)+.007*FMath::Cos(4.*A);
                const FVector Pith=Spoke(N*2.15)*.017*(1.-Radius);
                return Center+Along*(T*Half)+Pith+Spoke(A)*(Radius*(.166+Ridge));
            };
            for (int32 I=0;I<32;++I)
            {
                constexpr int32 Bark[]={2,1,3,0,1,2,3,1,0,2,1};
                for (int32 K=0;K<4;++K)
                {
                    const double A=-1.+K*.5,B=A+.5;
                    const int32 Shade=Bark[(I+3*N)%11];
                    Quad((I+K+N)%9 ? Shade : 1,Edge(I,A,1.),Edge(I+1,A,1.),Edge(I+1,B,1.),Edge(I,B,1.));
                }
                for (int32 End : {-1,1})
                {
                    const int32 J=I+End;
                    constexpr double Ring[]={1.,.89,.79,.66,.57,.43,.34,.17,.1,0.};
                    constexpr int32 Tone[]={0,6,5,4,5,4,5,4,5};
                    for (int32 K=0;K<UE_ARRAY_COUNT(Tone);++K)
                    {
                        const double A=Ring[K],B=Ring[K+1];
                        const bool Split=K<4 && I==(6+N*11)%32;
                        Quad(Split ? 1 : Tone[K],Edge(I,End,A),Edge(J,End,A),Edge(J,End,B),Edge(I,End,B));
                    }
                }
            }
        }
        // Sweep a beveled strap along the outside arcs, with straight runs between them.
        const int32 Arc=Pair ? 18 : 12;
        const int32 Steps=(Arc+1)*(Pair ? 2 : 3);
        for (double S : {-1.,1.})
        {
            auto Strap=[&](int32 I,const FSection& Section)
            {
                const int32 Corner=(I%Steps)/(Arc+1);
                const double A=(Corner*Arc+I%(Arc+1)-9)*UE_DOUBLE_PI/18.;
                return Logs[Pair ? Corner*2 : Corner]+Spoke(A)*Section.Radius+Along*(S*.43+Section.Z);
            };
            constexpr FSection Profile[]={{-.047,.164},{-.047,.185,7},{-.036,.196,9},
                {-.023,.196,8},{-.017,.196,9},{.017,.196,7},{.023,.196,9},
                {.036,.196,8},{.047,.185,9},{.047,.164,7},{-.047,.164,7}};
            for (int32 I=0;I<Steps;++I)
            for (int32 K=1;K<UE_ARRAY_COUNT(Profile);++K)
            {
                const auto& A=Profile[K-1];
                const auto& B=Profile[K];
                Quad(B.Finish,Strap(I,A),Strap(I+1,A),Strap(I+1,B),Strap(I,B));
            }
        }
    }

    void Shape(int32 Type)
    {
        const FVector O=FVector::ZeroVector,Z=FVector::UpVector;
        switch (Type)
        {
        case 0: // Iron. Dense octagonal billet locked inside two forged collars.
            Cut(O,Z,8,{{-.44,0.},{-.38,.19,8},{-.27,.26,2},{-.24,.26,5},
                {-.16,.23,2},{.16,.23,2},{.24,.26,4},{.27,.26,5},
                {.38,.19,8},{.44,0.,4}});
            for (double S : {-1.,1.})
                Band(Z*(.19*S),Z,.297,.036,5);
            for (int32 I=0;I<8;++I)
            {
                const FVector R=Radial(I*UE_DOUBLE_PI/4.);
                Cut(R*.271,Z,6,{{-.173,0.},{-.12,.074,8},{.115,.074,2},
                    {.157,.062,9},{.17,0.,7}});
                Gem(R*.323-Z*.091,R*.323+Z*.098,.026,5);
            }
            break;

        case 1: // Copper. A bright spindle wrapped in a continuous double helix.
            Gem(-Z*.46,Z*.46,.172,10);
            for (double S : {-1.,1.})
            {
                const FVector End=Z*S;
                Cut(End*.268,End,12,{{0.,0.},{0.,.212,7},{.038,.227,8},
                    {.054,.227,5},{.079,.198,8},{.079,0.,9}});
                // Sweep one connected octagonal wire per strand. The local
                // radial axis stays perpendicular to the tangent at every turn.
                auto Coil=[S](double U,int32 Corner)
                {
                    constexpr double Sweep=UE_DOUBLE_PI*3.5;
                    const FVector X=Radial(U*Sweep)*S;
                    const FVector Along(-.24*Sweep*X.Y,.24*Sweep*X.X,.58);
                    const FVector Y=FVector::CrossProduct(Along,X).GetSafeNormal();
                    const FVector Center=X*.24+FVector(0.,0.,U*.58-.29);
                    const FVector Offset=Radial(Corner*UE_DOUBLE_PI/4.);
                    return Corner<0 ? Center : Center+(X*Offset.X+Y*Offset.Y)*.057;
                };
                for (int32 J=0;J<8;++J)
                {
                    Faces[5].Triangle(Coil(0.,-1),Coil(0.,J+1),Coil(0.,J));
                    Faces[5].Triangle(Coil(1.,-1),Coil(1.,J),Coil(1.,J+1));
                    constexpr int32 Metal[]={8,9,8,7,8,8,7,9};
                    for (int32 I=0;I<72;++I)
                    {
                        const double U=I/72.,V=(I+1)/72.;
                        auto& Skin=Faces[I%8==2 ? 5 : Metal[J]];
                        Skin.Triangle(Coil(U,J),Coil(U,J+1),Coil(V,J+1));
                        Skin.Triangle(Coil(U,J),Coil(V,J+1),Coil(V,J));
                    }
                }
            }
            break;

        case 2: // Silica. The centre spear grows above a spray of smaller points.
            Gem({0.,0.,-.41},{.025,-.04,.49},.187,7);
            for (int32 I=0;I<7;++I)
            {
                const FVector R=Radial(I*UE_DOUBLE_TWO_PI/7.);
                Gem(R*.046-Z*.345,R*(.29+.032*(I%2))+Z*(.049+.1*(I%3)),.088+.013*(I%3));
            }
            Band(-Z*.207,Z,.231,.022,5);
            Gem(-Z*.472,-Z*.245,.134);
            break;

        case 3: // Titanium. Crossed gimbals around a double-pointed cut core.
            Cut(O,Z,7,{{-.33,0.},{-.108,.179,4,.35},{-.032,.199,2},
                {.032,.199,5},{.108,.179,2,.35},{.33,0.,4}});
            for (double S : {-1.,1.})
            {
                const FVector N(.67*S,.71,.27);
                Band(O,N,.336+.047*S,.023,5);
                Gem(Z*(S*.309),Z*(S*.476),.068);
                Band(Z*(S*.356),Z,.075,.013,6);
            }
            Band(O,Z,.259,.011,5);
            break;

        case 4: // Water. Pear-cut droplet with off-axis beads over a ripple.
            Cut(O,Z,12,{{-.321,0.},{-.28,.142,2},{-.159,.229,2,.23},
                {-.029,.245,4},{.097,.196,2,.23},{.242,.109,4},
                {.385,.042,4,.23},{.477,0.,6}});
            Band(-Z*.368,Z,.291,.014,5);
            Band(-Z*.414,Z,.194,.009,6);
            for (int32 I=0;I<5;++I)
            {
                const FVector P=Radial(I*UE_DOUBLE_TWO_PI/5.)*.321+Z*(.07*I-.17);
                const double R=.036+.011*(I%3);
                Cut(P,Z,7,{{-R,0.},{0.,R,4},{.76*R,.66*R,5},{R,0.,6}});
            }
            break;

        case 5: // Nutrients. A seed protected by two staggered whorls of leaves.
            Gem(-Z*.429,Z*.45,.156,9);
            for (int32 I=0;I<10;++I)
            {
                const double A=I*UE_DOUBLE_PI/5.;
                const FVector R=Radial(A),T=Radial(A+.5*UE_DOUBLE_PI);
                const FVector Base=R*.036-Z*(I%2 ? .31 : .38);
                const FVector Tip=R*(I%2 ? .226 : .379)+Z*(I%2 ? .382 : .095);
                const FVector Mid=R*(I%2 ? .239 : .24)-Z*(I%2 ? .02 : .236);
                for (double S : {-1.,1.})
                {
                    const FVector Edge=Mid+T*(.108*S);
                    const FVector Rib=Mid+R*(.077*S);
                    Faces[2].Triangle(Base,Edge,Rib);
                    Faces[3].Triangle(Edge,Tip,Rib);
                    Faces[4].Triangle(Base,Rib,Mid-T*(.108*S));
                    Faces[5].Triangle(Mid-T*(.108*S),Rib,Tip);
                }
            }
            Band(-Z*.307,Z,.166,.02,5);
            break;
        }
    }
};
}

void AAquilaTreasureRoom::RevealTimber(int32 Kind,int32 Count)
{
    // A partial first trip can bring back just two logs. Otherwise show a sample of three.
    using namespace AquilaRelics;
    if (!TimberBundle || bTimberPair!=(Count==2))
    {
        if (TimberBundle) TimberBundle->DestroyComponent();
        bTimberPair=Count==2;
        TimberBundle=NewObject<UProceduralMeshComponent>(this);
        TimberBundle->SetupAttachment(TimberRack);
        TimberBundle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        TimberBundle->SetGenerateOverlapEvents(false);
        TimberBundle->SetCastShadow(false);
        TimberBundle->SetCanEverAffectNavigation(false);
        FStone Stack;
        Stack.Bundle(bTimberPair);
        for (int32 I=0;I<UE_ARRAY_COUNT(Stack.Faces);++I)
        {
            const auto& Face=Stack.Faces[I];
            TimberBundle->CreateMeshSection_LinearColor(I,Face.Vertices,Face.Indices,Face.Normals,{},{},{},false);
            auto* Mat=UMaterialInstanceDynamic::Create(Stripe->Parent,TimberBundle);
            Mat->SetScalarParameterValue(TEXT("Glow"),1.f);
            TimberBundle->SetMaterial(I,Mat);
        }
        TimberBundle->RegisterComponent();
    }
    struct FPigment { FLinearColor Bark, Grain; };
    static const FPigment Wood[AquilaWood::Count]={
        {{.32f,.135f,.04f},{1.f,.61f,.27f}}, {{.44f,.134f,.032f},{1.f,.48f,.19f}},
        {{.416f,.042f,.025f},{1.f,.33f,.12f}}, {{.6f,.7f,.75f},{.55f,.96f,.98f}},
        {{.16f,.044f,.35f},{.81f,.45f,1.f}}};
    const auto& W=Wood[Kind];
    const FLinearColor Palette[]={W.Bark*.15f,W.Bark*.47f,W.Bark*.84f,W.Bark*1.33f,
        W.Grain*.35f,W.Grain*.85f,W.Grain*1.36f,FLinearColor(.038f,.054f,.074f),
        FLinearColor(.47f,.25f,.094f),FLinearColor(1.52f,.9f,.35f)};
    for (int32 I=0;I<UE_ARRAY_COUNT(Palette);++I)
        CastChecked<UMaterialInstanceDynamic>(TimberBundle->GetMaterial(I))->SetVectorParameterValue(TEXT("Color"),Palette[I]);
    TimberLabel->SetText(FText::FromString(FString::Printf(TEXT("+%d  %s"),Count,AquilaWood::Name(Kind)).ToUpper()));
    TimberLabel->SetWorldSize(16.9f);
    const double Width=TimberLabel->GetTextLocalSize().Y;
    if (Width>146.) TimberLabel->SetWorldSize(float(16.9*146./Width));
}

void AAquilaTreasureRoom::Sculpt(int32 Type,int32 Grade,USceneComponent* Pivot)
{
    using namespace AquilaRelics;
    auto* Mesh=NewObject<UProceduralMeshComponent>(this);
    Mesh->SetupAttachment(Pivot);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(false);
    Mesh->SetCanEverAffectNavigation(false);
    FStone Stone;
    Stone.Shape(Type);
    const FLinearColor Hue(Tint(Grade));
    const FLinearColor Metal=Type==1 ? FLinearColor(.95f,.287f,.089f) :
        Type==0 || Type==3 ? FLinearColor(.518f,.699f,.818f) : FLinearColor(.831f,.536f,.239f);
    const FLinearColor White=FLinearColor::White;
    const FLinearColor Palette[]={Hue*.038f,Hue*.099f,Hue*.254f,Hue*.553f,Hue*1.15f,
        Hue*2.87f,Hue*2.47f+White*2.f,Metal*.086f,Metal*.35f,Metal*1.17f};
    for (int32 I=0;I<UE_ARRAY_COUNT(Palette);++I)
    {
        const auto& PartFace=Stone.Faces[I];
        if (PartFace.Indices.IsEmpty()) continue;
        auto* Mat=UMaterialInstanceDynamic::Create(Stripe->Parent,Mesh);
        Mat->SetVectorParameterValue(TEXT("Color"),Palette[I]);
        Mat->SetScalarParameterValue(TEXT("Glow"),1.f);
        Mesh->CreateMeshSection_LinearColor(I,PartFace.Vertices,PartFace.Indices,PartFace.Normals,{},{},{},false);
        Mesh->SetMaterial(I,Mat);
    }
    Mesh->RegisterComponent();
}
