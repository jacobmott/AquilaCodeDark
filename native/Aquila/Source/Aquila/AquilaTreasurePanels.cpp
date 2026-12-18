#include "AquilaTreasureRoom.h"
#include "AquilaGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace AquilaTreasure
{
const FColor Cool(154,222,255), Warm(255,195,112), White(235,247,255);
}

FColor AAquilaTreasureRoom::Tint(int32 Grade)
{
    static const FColor Colors[]={{183,196,206},{86,242,142},{63,166,255},{198,111,255},{255,136,43},{255,233,45}};
    return Colors[FMath::Clamp(Grade,0,5)];
}

void AAquilaTreasureRoom::Button(int32 Index,FTransform Face,double Width,double Height,double Font)
{
    auto& B=Keys[Index];
    B.Face=Face;
    B.Width=Width;
    B.Height=Height;
    const auto Rotation=Face.Rotator();
    auto* Surface=Index<=Wreck ? Sides[0].Get() : RootComponent.Get();
    B.Plate=Project(Surface,Paint[0],Face,Width,Height,3);
    B.Ink=Sign(TEXT(""),Face.TransformPosition({.008,0,0}),Font,AquilaTreasure::White,90.,Surface);
    B.Ink->SetRelativeRotation(Rotation);
}

void AAquilaTreasureRoom::BuildPanels()
{
    using namespace AquilaTreasure;
    const FLinearColor Colors[]={{.014f,.054f,.091f,.49f},{.01f,.27f,.48f,.62f},
        {.012f,.51f,.76f,.67f},{1.f,.335f,.025f,.74f},{.03f,1.f,.68f,.78f}};
    for (auto Color : Colors) Paint.Add(PaintLight(Glass,Color));
    for (int I=0; I<6; ++I)
    {
        FLinearColor Color=FLinearColor(Tint(I))*.72f;
        Color.A=.64f;
        Paint.Add(PaintLight(Glass,Color));
    }
    const FRotator Front(0,180,0);
    // Project into open floor space. Only the pallet and surrounding cargo racks are solid.
    auto* Field=PaintLight(Glass,{.004f,.058f,.106f,.74f});
    auto* Scan=PaintLight(Mist,{.02f,1.25f,2.15f,.34f});
    auto Wall=[&](double Y,double Z,double W,double H)
    {
        const FTransform Frame(Front,FVector(1.51,Y,Z));
        auto* Panel=Y==0. ? RootComponent.Get() : Sides[Y>0. ? 1 : 0].Get();
        auto* Sheet=Project(Panel,Field,Frame,W,H,-3);
        if (Y==0.) return Sheet;
        for (double S : {-1.,1.})
            for (double T : {-1.,1.})
            {
                Part({1.47,Y+S*(W*.5-.159),Z+T*H*.5},{.012,.318,.017},Ice,false,FRotator::ZeroRotator,BoxShape,Panel);
                Part({1.47,Y+S*W*.5,Z+T*(H*.5-.118)},{.012,.014,.236},Ice,false,FRotator::ZeroRotator,BoxShape,Panel);
            }
        return Sheet;
    };
    for (int I=0; I<2; ++I)
    {
        const double Y=I ? 3.17 : -3.17;
        Sides[I]=BridgeFrame(RootComponent,FVector::ZeroVector);
        Wall(Y,2.53,3.02,3.56);
        Sweep[I]=Project(Sides[I],Scan,FTransform(Front,FVector(1.485,Y,1.)),3.,.14,-2);
        Part({1.51,Y,.025},{.19,2.87,.045},Graphite,false);
        Part({1.51,Y,.056},{.045,2.71,.019},Window,false);
        for (int N=-4;N<=4;++N)
            Part({1.47,Y+.33*N,.722},{.012,.035,.019},Ice,false,FRotator::ZeroRotator,BoxShape,Sides[I]);
    }
    Centre=Wall(0,3.28,2.98,2.06);
    Heading=Sign(TEXT("TREASURE ROOM"),{1.43,0,4.016},.254,Warm,180.);
    Sign(TEXT("SHUTTLE   /   01"),{1.43,-3.17,4.02},.225,Cool,180.,Sides[0]);
    for (int32 I=0;I<3;++I)
    {
        const double Z=3.47-.92*I;
        Button(I,FTransform(Front,FVector(1.41,-3.17,Z)),2.63,.415,.181);
        Outpost[I]=Sign(TEXT(""),{1.43,-3.17,Z-.419},.137,White,180.,Sides[0]);
    }
    Status=Sign(TEXT(""),{1.43,-3.17,1.033},.14,Warm,180.,Sides[0]);
    Part({1.44,-3.17,1.261},{.018,2.46,.014},Ice,false,FRotator::ZeroRotator,BoxShape,Sides[0]);
    Shuttle=NewObject<UStaticMeshComponent>(this);
    Shuttle->SetupAttachment(Sides[0]);
    Shuttle->SetStaticMesh(Cube);
    Shuttle->SetRelativeRotation(FRotator(0,0,45));
    Shuttle->SetRelativeScale3D({.045,.084,.084});
    Shuttle->SetMaterial(0,Materials[Ice]);
    Shuttle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shuttle->RegisterComponent();
    Manifest=Sign(TEXT(""),{1.43,3.17,4.065},.203,Warm,180.,Sides[1]);
    for (int32 I=0;I<6;++I)
    {
        const double Z=3.513-I*.387;
        Part({1.45,3.17,Z-.19},{.015,2.66,.005},Ice,false,FRotator::ZeroRotator,BoxShape,Sides[1]);
        Detail[I]=Sign(TEXT(""),{1.43,3.17,Z},.16,Tint(I),180.,Sides[1]);
        Receipt[I]=Sign(TEXT(""),{1.432,0,3.67-I*.225},.162,White,180.);
        const TCHAR* Names[]={TEXT("GRY"),TEXT("GRN"),TEXT("BLU"),TEXT("PUR"),TEXT("ORG"),TEXT("YEL")};
        Column[I]=Sign(Names[I],{1.43,2.785+.33*I,3.79},.121,Tint(I),180.,Sides[1]);
        for (int32 J=0;J<6;++J)
            Amount[I][J]=Sign(TEXT(""),{1.43,2.785+.33*J,Z},.145,Tint(J),180.,Sides[1]);
    }
    Footer=Sign(TEXT(""),{1.43,3.17,1.095},.153,Cool,180.,Sides[1]);

    // Angled banks wrap around the operator. Upper keys select a bin by color and name.
    for (int32 I=-1;I<=1;++I)
    {
        const FRotator R(59.,180.+I*21.,0);
        const FTransform Frame(R,FVector(-1.93-.34*FMath::Abs(I),1.945*I,.76));
        auto At=[&](double X,double U,double V){ return Frame.TransformPosition(FVector(X,-U,V)); };
        Project(RootComponent,Field,Frame,1.91,.97,-1);
        Part(At(.035,0,.439),{.008,1.77,.012},I==0 ? Amber : Ice,false,R);
        for (double S : {-1.,1.})
        {
            Part(At(.035,S*.93,.36),{.009,.013,.17},Ice,false,R);
            Part(At(.035,S*.847,-.45),{.009,.17,.012},Ice,false,R);
        }
        Part({Frame.GetLocation().X,1.945*I,.026},{.12,1.61,.05},Graphite,false,FRotator(0,I*21.,0));
        Part({Frame.GetLocation().X,1.945*I,.055},{.041,1.38,.014},Window,false,FRotator(0,I*21.,0));
        for (int32 S=0;S<2;++S)
            Button(Bin0+2*(I+1)+S,FTransform(R,At(.086,S?.453:-.453,.199)),.844,.333,.106);
        if (I<=0) Button(I<0 ? Suit : OpenCrate,FTransform(R,At(.086,0,-.196)),1.75,.338,I<0?.115:.155);
        else
        {
            Button(Stock,FTransform(R,At(.086,-.332,-.196)),1.07,.338,.107);
            Button(Exit,FTransform(R,At(.086,.573,-.196)),.61,.338,.115);
        }
    }
    Project(RootComponent,Field,FTransform(Front,FVector(-2.51,0,.309)),3.18,.30);
    Prompt=Sign(TEXT(""),{-2.55,0,.309},.096,Cool,180.);
}

void AAquilaTreasureRoom::Highlight(int32 Index)
{
    if (Index<0 || Index>=KeyCount) return;
    auto& B=Keys[Index];
    const bool Bin=Index>=Bin0;
    const bool Active=(Bin && Index-Bin0==Tier) || Index==OpenCrate;
    const int32 Pick=!B.Enabled ? 0 : Hover==Index ? 4 : Bin ? 5+Index-Bin0 : Active ? 3 : Index==Garden ? 2 : 1;
    B.Plate->SetMaterial(0,Paint[Pick]);
    B.Ink->SetTextRenderColor(Bin && !B.Enabled ? Tint(Index-Bin0) :
        B.Enabled ? AquilaTreasure::White : FColor(166,203,222));
    if (Index==Suit && Prompt && !Mode->bCargoFault)
        Prompt->SetText(Hover==Suit && B.Enabled ? INVTEXT("TRADE 5 UNITS    /    LOWEST GRADE FIRST") :
            INVTEXT("LOOK + CLICK OR F    /    WASD WALK    /    ESC EXIT"));
}

void AAquilaTreasureRoom::Label(int32 Index,const FString& Text,bool Enabled)
{
    Keys[Index].Enabled=Enabled;
    Keys[Index].Ink->SetText(FText::FromString(Text));
    Highlight(Index);
}

FTransform AAquilaTreasureRoom::KeyPose(int32 Key) const
{
    auto Pose=Keys[Key].Face;
    if (Key<=Wreck) Pose.AddToTranslation(Sides[0]->GetRelativeLocation()*.01);
    return Pose;
}

int32 AAquilaTreasureRoom::PointedAt(const FVector& Origin,const FVector& Aim) const
{
    int32 Result=INDEX_NONE;
    double Best=14.;
    for (int32 K=0; K<KeyCount; ++K)
    {
        const auto& B=Keys[K];
        if (!B.Enabled) continue;
        const auto Pose=KeyPose(K);
        const FVector Eye=Pose.InverseTransformPosition(Origin), Ray=Pose.InverseTransformVectorNoScale(Aim);
        if (Eye.X<0 || Ray.X>=-.01) continue;
        const double Distance=-Eye.X/Ray.X;
        const FVector At=Eye+Ray*Distance;
        if (Distance>=Best || FMath::Abs(At.Y)>.5*B.Width || FMath::Abs(At.Z)>.5*B.Height) continue;
        Best=Distance;
        Result=K;
    }
    // The visible crate itself works as well as the open switch. The nearer desk still wins.
    if (Tier>=0 && Reveal==0.f && Keys[OpenCrate].Enabled &&
        FMath::LineBoxIntersection(FBox(FVector(-.61,-.84,.61),FVector(.53,.84,1.68)),Origin,Origin+Aim*Best,Aim*Best))
        return OpenCrate;
    return Result;
}
