#include "AquilaTreasureRoom.h"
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
