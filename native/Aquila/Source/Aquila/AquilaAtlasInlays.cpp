#include "AquilaAtlas.h"
#include "AquilaTune.h"
#include "ProceduralMeshComponent.h"
#include "AquilaInspection.h"
#include "AquilaOrbitStage.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void AAquilaAtlas::PrepareTools()
{
    // A separately cleared pool keeps a second draw or a moving combat camera
    // from leaving duplicate controls in the live simulation.
    if (Coast) Coast->SetVisibility(bGround);
    if (MineTerrain) MineTerrain->SetVisibility(bGround && !bVisiting && Yard.Battle.bDrilling);
    if (ForestTerrain) ForestTerrain->SetVisibility(bGround && !bVisiting && Yard.Battle.bLogging);
    if (Sky) Sky->SetVisibility(bGround);
    Inlays.Reset();
    Reading=INDEX_NONE;
    if (!Tools)
    {
        Tools=GetWorld()->SpawnActor<AAquilaOrbitStage>(GetActorLocation(),FRotator::ZeroRotator);
        Tools->SetupStage();
        for (auto* Part : {Tools->Planet.Get(),Tools->Air.Get(),Tools->Weather.Get()})
            Part->SetVisibility(false);
        InlayLight=CastChecked<UMaterialInstanceDynamic>(Tools->Effects[AquilaOrbitArt::Inset]->GetMaterial(0));
        InlayLight->SetVectorParameterValue(TEXT("Color"),FLinearColor(.22f,1.47f,1.96f));
    }
    Tools->SetActorHiddenInGame(false);
    Tools->Used=Tools->DrawnHulls=0;
    for (auto& Batch : Tools->Effects) Batch->ClearInstances();
    InlayLight->SetScalarParameterValue(TEXT("Glow"),1.18f);
}

void AAquilaAtlas::Metal(int32 Material,FVector At,FVector Size,FQuat Face)
{
    Tools->Shape(Material,At,Size,Face);
}

void AAquilaAtlas::Etch(int32 Key,FVector Surface,FQuat Face,double Width,const FString& Hint)
{
    using namespace AquilaOrbitArt;
    if (Width<=0. || Hint.IsEmpty()) return;
    const FVector Normal=Face.GetForwardVector();
    // Cut a dark channel in the casting. Copper shoulders stand proud of the luminous strokes.
    auto Cut=[&](int32 Coat,FVector P,FVector Span)
    {
        Metal(Coat,Surface+Face.RotateVector(P*Width),Span*Width,Face);
    };
    Cut(Steel,{-.018,0,0},{.124,1.,1.});
    Cut(Slate,{.037,0,0},{.034,.88,.88});
    for (double Side : {-1.,1.})
        Cut(Alloy,{.054,Side*.47,0},{.034,.06,.93});
    Inlays.Add({Key,Surface+Normal*(Width*.062),Face,Width,Hint});
}

void AAquilaAtlas::Instrument(int32 Key,FVector At,double Radius,int32 Kind,const FString& Hint,bool On,FQuat Face)
{
    using namespace AquilaOrbitArt;
    const FVector Out=Face.GetForwardVector(),Up=Face.GetUpVector();
    const bool Lit=Key!=INDEX_NONE && Focus==Key;
    // A gauge intercepts a course click, even when it has no command.
    Nodes.Add({Key==INDEX_NONE ? ReadOnly : Key,At,Radius,Radius,Hint});
    const int32 Edge=Lit ? Amber : On ? Mint : Ice;
    const bool Cockpit=Plane==Raid || Plane==Orbit;
    // Machined polygonal socket with a recessed model and asymmetric indexing teeth.
    for (int32 I=0; I<8; ++I)
    {
        if (!Cockpit && I!=3 && I!=4 && I!=5 && !On && !Lit) continue;
        const FQuat Q=Face*FQuat(FVector::ForwardVector,I*UE_DOUBLE_PI/4.);
        const FVector Rim=At+Q.GetUpVector()*(Radius*.81);
        Metal(I%2 ? Steel : Dark,Rim-Out*(.135*Radius),Radius*FVector(.51,.689,.195),Q);
        if (I!=4 && (I%2==0 || On))
            Metal(Edge,Rim+Out*(.13*Radius),Radius*FVector(.056,.415,.056),Q);
        if (Cockpit && I<4)
            Metal(Slate,At-Out*(Radius*.29),Radius*FVector(.175,.64,1.53),Q);
    }
    const double Yaw=(Kind==AquilaDockArt::Gate && (Key==Earlier || Key==Previous || Key==JumpBack)) ? 0. : 180.;
    const FVector Center=At+Up*(Radius*.122)+Out*(.061*Radius);
    if (Kind==AquilaDockArt::Fighter || Kind==AquilaDockArt::Hull0+3)
    {
        // Bright scale models for the unlit side of the panel. Keep a legible
        // delta wing and a broad twin-engine keel at the smallest dial size.
        const bool Wing=Kind==AquilaDockArt::Fighter;
        const FQuat Bank=Face*FRotator(0.,0.,Wing ? -31. : 46.).Quaternion();
        auto CastPart=[&](int32 Paint,FVector Point,FVector Span,double Roll=0.)
        {
            Metal(Paint,Center+Bank.RotateVector(Point*Radius),Span*Radius,Bank*FRotator(0.,0.,Roll).Quaternion());
        };
        CastPart(Alloy,{.066,0.,0.},{.19,Wing ? .163 : .341,1.12});
        CastPart(Pearl,{.185,0.,.245},{.079,.092,.53});
        for (double S : {-1.,1.})
        {
            if (Wing)
            {
                CastPart(Alloy,{0.,.244*S,-.117},{.197,.209,.765},-S*48.);
                CastPart(Ice,{.118,.37*S,-.245},{.075,.061,.381},-S*48.);
            }
            else
            {
                CastPart(Steel,{.06,.29*S,.093},{.24,.24,.81});
                CastPart(Alloy,{.157,.292*S,.126},{.128,.12,.62});
                CastPart(Pearl,{.165,.29*S,.48},{.077,.11,.163});
            }
            CastPart(Dark,{.114,S*(Wing ? .111 : .23),-.26},{.186,.148,.38});
            CastPart(Lit ? Amber : Mint,{.12,S*(Wing ? .111 : .23),-.48},{.187,.112,.1});
        }
    }
    else Tools->Prop(Kind,Center,Radius*(Cockpit ? .68 : .84),Yaw,Lit || On,Face);
    if (!Cockpit)
        Metal(Steel,At-Up*(Radius*.29)-Out*(Radius*.18),FVector(.23,.18,.82)*Radius,Face);
    Metal(Dark,At-Up*(.65*Radius)+Out*(.16*Radius),Radius*FVector(.4,.56,.50),Face);
    Etch(Key,At-Up*(.65*Radius)+Out*(.36*Radius),Face,(Radius>100. ? .33 : .46)*Radius,Hint);
}

int32 AAquilaAtlas::FindInlay(FVector Ray,int32* Nearby) const
{
    if (Nearby) *Nearby=INDEX_NONE;
    if (Ray.IsNearlyZero() || Look.Vector().Dot(Ray)<=0. || Warp>0.f ||
        (Plane==Berth && Course>0.f) || (Plane<=System && !ChartReady())) return INDEX_NONE;
    int32 Best=INDEX_NONE;
    double Nearest=MAX_dbl;
    double BestAngle=MAX_dbl;
    for (int32 I=0; I<Inlays.Num(); ++I)
    {
        const auto& T=Inlays[I];
        const FVector Normal=T.Face.GetForwardVector();
        const double Facing=Normal.Dot(Ray);
        if (Facing>=-.14) continue;
        const double Range=(T.Center-Eye).Dot(Normal)/Facing;
        if (Range<=0. || (!Nearby && Range>=Nearest)) continue;
        const FVector Offset=T.Face.UnrotateVector(Eye+Range*Ray-T.Center);
        const bool Direct=FMath::Max(FMath::Abs(Offset.Y),FMath::Abs(Offset.Z))<=T.Width*.5;
        // Approach only lights a rim. It never enlarges the part that intercepts a click.
        const double Angle=Offset.Size()/Range;
        if (!Direct && (!Nearby || Angle>FMath::Clamp(2.2*T.Width/Range,.043,.155) || Angle>=BestAngle)) continue;
        // Ignore an inscription hidden behind a nearer control.
        bool Blocked=false;
        for (const auto& Node : Nodes)
        {
            if (Node.Key==(T.Key==INDEX_NONE ? ReadOnly : T.Key)) continue;
            const FVector P=Node.Center-Eye;
            const double Depth=P.Dot(Ray);
            const double R=FMath::Min(Node.HalfWidth,Node.HalfHeight);
            if (Depth>0. && Depth+R*.45<Range && (P-Ray*Depth).SizeSquared()<R*R*.57)
            {
                Blocked=true;
                break;
            }
        }
        if (Blocked) continue;
        if (Direct && Range<Nearest) { Nearest=Range; Best=I; }
        if (Nearby && Angle<BestAngle) { BestAngle=Angle; *Nearby=I; }
    }
    return Best;
}

void AAquilaAtlas::ResetInspection()
{
    PinIndex=PinKey=QuietIndex=ApproachMark=LightIndex=Reading=INDEX_NONE;
    bInvite=true;
}

FVector AAquilaAtlas::MarkAnchor(const Inlay& Item) const
{
    // Passive gauges share one key. Track each mount in its own reference frame.
    return Plane==Raid || Plane==Orbit ? Look.UnrotateVector(Item.Center-Eye) : Item.Center;
}

bool AAquilaAtlas::DismissInspection()
{
    if (PinIndex==INDEX_NONE && Reading==INDEX_NONE) return false;
    QuietIndex=Reading;
    Reading=PinKey=PinIndex=LightIndex=INDEX_NONE;
    return true;
}

bool AAquilaAtlas::InspectClick(FVector Ray)
{
    const int32 HitIndex=FindInlay(Ray);
    if (HitIndex==INDEX_NONE)
    {
        if (PinIndex==INDEX_NONE) return false;
        DismissInspection();
        return true; // Consume the dismissal even over an order or the battle map.
    }
    if (HitIndex==PinIndex)
    {
        DismissInspection();
        QuietIndex=HitIndex;
        return true;
    }
    PinIndex=HitIndex;
    PinKey=Inlays[PinIndex].Key;
    PinAnchor=MarkAnchor(Inlays[PinIndex]);
    QuietIndex=INDEX_NONE;
    return true;
}

void AAquilaAtlas::ShowReading()
{
    using namespace AquilaOrbitArt;
    if (PinIndex!=INDEX_NONE)
    {
        // The instrument list is rebuilt every frame. A wave can replace a whole bank of controls.
        PinIndex=Inlays.IndexOfByPredicate([this](const Inlay& Item)
        {
            return Item.Key==PinKey && FVector::DistSquared(MarkAnchor(Item),PinAnchor)<FMath::Square(Item.Width);
        });
        if (PinIndex!=INDEX_NONE) PinAnchor=MarkAnchor(Inlays[PinIndex]);
        else PinKey=INDEX_NONE;
    }
    int32 NearIndex=INDEX_NONE;
    const int32 Hover=FindInlay(SurveyRay,&NearIndex);
    if (QuietIndex!=Hover) QuietIndex=INDEX_NONE;
    Reading=PinIndex!=INDEX_NONE ? PinIndex : Hover==QuietIndex ? INDEX_NONE : Hover;
    if (Hover!=INDEX_NONE) NearIndex=Hover;
    if (Reading!=INDEX_NONE || Hover!=INDEX_NONE) LightIndex=INDEX_NONE;
    else if (NearIndex!=INDEX_NONE && NearIndex!=ApproachMark)
    {
        LightIndex=NearIndex;
        LightStart=Time;
    }
    else if (bInvite && !Inlays.IsEmpty() && (Plane==Berth ? Course<=0.f : ChartReady()))
    {
        // A single invitation before the pointer arrives. Never flash the whole bank.
        const int32 Target=!Host ? int32(Expedition) : Plane==Berth && Deck==Industry ? int32(FitRecycler) : INDEX_NONE;
        if (Target!=INDEX_NONE)
        {
            LightIndex=Inlays.IndexOfByPredicate([Target](const Inlay& Item){ return Item.Key==Target; });
            LightStart=Time;
        }
        bInvite=false;
    }
    if (NearIndex!=INDEX_NONE || Reading!=INDEX_NONE) bInvite=false;
    ApproachMark=NearIndex;
    const double Progress=(Time-LightStart)/(AquilaTune::Get(AquilaTune::PortSweep)/1000.);
    if (Progress>=1. || Progress<0. || AquilaInspection::ReducedMotion()) LightIndex=INDEX_NONE;
    for (int32 I=0; I<Inlays.Num(); ++I)
        DrawMark(I,Reading==I,LightIndex==I ? Progress : -1.);
    if (!Inlays.IsValidIndex(Reading)) return;
    const auto& T=Inlays[Reading];
    const FVector Out=T.Face.GetForwardVector(), Side=T.Face.GetRightVector(), Up=T.Face.GetUpVector();
    const FVector Local=Look.UnrotateVector(T.Center-Eye);
    const double Hand=FMath::Abs(Local.Y)<Local.X*.05 ? 1. :
        Local.Y*Side.Dot(Look.Quaternion().GetRightVector())>0. ? -1. : 1.;
    const double Pixel=Local.X*(LensPixel>0. ? LensPixel : .00094194256);
    if (Pixel<=0. || T.Width<Pixel*2.) return;

    // A sliding brass-edged reader physically connects to the selected socket.
    // Its hinge stays tangent to that face, even during free flight.
    TArray<FString> Lines,Paragraphs;
    T.Hint.ParseIntoArrayLines(Paragraphs);
    int32 Longest=0;
    for (const auto& Paragraph : Paragraphs)
    {
        TArray<FString> Tokens;
        Paragraph.ParseIntoArrayWS(Tokens);
        FString Line;
        for (const auto& Word : Tokens)
        {
            if (!Line.IsEmpty() && Line.Len()+Word.Len()>25) { Lines.Add(Line); Line.Reset(); }
            if (Line.Len()) Line+=TEXT(" ");
            Line+=Word;
            Longest=FMath::Max(Longest,Line.Len());
        }
        if (Line.Len()) Lines.Add(Line);
    }
    if (!Lines.Num()) return;
    const double Width=26.*(2.+FMath::Max(7,Longest)*.59);
    const double Height=26.*(.78+Lines.Num()*1.09);
    double Drop=FMath::Clamp(-Local.Z/Pixel*.44,-Height*.53,Height*.53);
    if (LensPixel>0. && FMath::Abs(Local.Z)>282.*Pixel)
        Drop=-FMath::Sign(Local.Z)*(.52*Height+55.);
    const FVector Pivot=T.Center+Side*(Hand*T.Width*.461);
    const FVector Elbow=Pivot+Out*FMath::Max(T.Width*.53,Pixel*14.);
    const FVector Leaf=Elbow+Side*(Pixel*Hand*(15.+Width*.5))+Up*(Drop*Pixel);

    // Extend the arm enough to clear any nearer stand along the reader.
    // Preserve the engraved hinge and the full perspective of the panel.
    const FVector Forward=Look.Vector();
    const double Far=(Leaf-Eye).Dot(Forward)+Pixel*.5*(Width*FMath::Abs(Side.Dot(Forward))+
        Height*FMath::Abs(Up.Dot(Forward)));
    if (Far<=0.) return;
    double Reach=1.;
    for (const auto& Control : Nodes)
    {
        const FVector P=Control.Center-Eye;
        const double Depth=P.Dot(Forward);
        if (Depth<=0. || Control.Key==T.Key) continue;
        const double R=FMath::Max(Control.HalfWidth,Control.HalfHeight);
        const double Span=R+Depth*.000942*FMath::Max(Width*.66,Height);
        const FVector Projected=(Leaf-Eye)*(Depth/FMath::Max(Pixel,(Leaf-Eye).Dot(Forward)));
        if ((P-Projected).SizeSquared()<Span*Span)
            Reach=FMath::Min(Reach,(Depth-R*1.45)/Far);
    }
    Reach=FMath::Clamp(Reach,.28,LensPixel>0. ? .46 : 1.);
    const FVector Hinge=Eye+(Elbow-Eye)*Reach;
    const FVector At=Eye+(Leaf-Eye)*Reach;
    const double U=Pixel*Reach, W=Width*U,H=Height*U,Type=26.*U;
    const FVector Pin=Hinge+Side*(Hand*15.*U);
    Tools->Segment(Steel,Pivot,Hinge,8.*U);
    Tools->Segment(Amber,Pivot+Up*(3.7*U),Hinge+Up*(3.7*U),1.7*U);
    Tools->Segment(Steel,Hinge,Pin,9.*U);
    Tools->Segment(Steel,Pin,Pin+Up*(Drop*U),9.*U);
    Metal(Lamp,Hinge+Out*U*5.,U*FVector(2.,7.,8.),T.Face);
    Metal(Steel,At,{U*9.,W,H},T.Face);
    Metal(Slate,At+Out*(4.*U),{U*4.,W-6.*U,H-6.*U},T.Face);
    Metal(Amber,At+Out*(6.*U)-Side*(Hand*(W*.5-7.*U)),{2.*U,5.*U,H*.74},T.Face);
    for (int32 I=0; I<Lines.Num(); ++I)
    {
        const double Z=Type*1.09*((Lines.Num()-1.)*.5-I);
        WriteAt(At+Up*Z+Out*(U*7.),T.Face,Lines[I],Type,I==0 ? FColor(255,228,170) : FColor(166,239,255));
    }
}
