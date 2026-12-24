#include "AquilaAtlas.h"
#include "AquilaTune.h"
#include "AquilaDeckRobot.h"
#include "AquilaGameMode.h"
#include "AquilaInspection.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"

// Dispatch's supply bench. All work, including the case between the jaws,
// derives from the saved order. Camera changes never move inventory.
void AAquilaAtlas::DrawWorkshop()
{
    using namespace AquilaOrbitArt;
    using C=FAquilaCargo;
    namespace D=AquilaDockArt;
    Nodes.Reset();
    PrepareTools();
    TextCount=0;
    const auto& Hold=Mode->Cargo;
    const bool Steady=AquilaInspection::ReducedMotion();
    const bool Busy=Hold.Order()==C::MagazineJob, Ready=Hold.CanMake(C::MagazineJob);
    const bool Loaded=Hold.LoadState()!=C::Empty, Armed=Hold.LoadState()==C::Armed;
    const bool Gone=Hold.LoadState()==C::Deployed, Fault=Mode->bCargoFault;
    const double P=Busy ? Hold.Progress() : Loaded ? 1. : 0.;
    auto Move=[P](double A,double B){return FMath::SmoothStep(A,B,P);};
    Eye={-574.,0.,255.};
    Look=(FVector(0.,0.,96.)-Eye).Rotation();
    Tools->DrawHorizon(Eye,AquilaAtlas::Describe(0,0,0));
    const FQuat Front=FRotator(16.,180.,0.).Quaternion();
    auto Box=[&](int32 Finish,FVector At,FVector Size){Metal(Finish,At,Size);};
    // Ribbed flight deck and twin guide rails.
    Box(Slate,{70.,0.,-21.},{540.,848.,30.});
    for (int32 I=-8;I<=8;++I)
    {
        const double Y=I*49.;
        Box(I%3 ? Dark : Steel,{70.,Y,-4.},{533.,47.,6.});
        Box(Alloy,{-179.,Y,0.},{19.,42.,3.});
        Box(Ice,{308.,Y,0.},{3.,28.,3.});
        Box(I==0 ? Amber : Steel,{-122.,Y,0.},{10.,3.,2.});
    }
    for (double S:{-1.,1.})
    {
        Box(Steel,{-65.+S*21.,0.,0.},{12.,456.,2.});
        Box(Amber,{-65.+S*32.,0.,0.},{2.,456.,2.});
        Box(Steel,{230.,S*374.,56.},{48.,40.,116.});
        Box(Ice,{205.,S*374.,78.},{4.,18.,46.});
    }
    // Iron leaves the vault in two billets and passes under the stamping head.
    Box(Slate,{79.,-308.,68.},{129.,105.,138.});
    Box(Steel,{79.,-308.,141.},{142.,119.,12.});
    const int32 Iron=Hold.Units(0);
    for (int32 I=0;I<4;++I)
    {
        Box(Steel,{11.,-308.,31.+28.*I},{9.,89.,24.});
        Box(I<Iron ? Amber : Dark,{5.,-308.,31.+28.*I},{5.,69.,6.});
    }
    Box(Steel,{54.,-208.,46.},{50.,125.,16.});
    for (double Sign:{-1.,1.}) Box(Dark,{54.+Sign*21.,-206.,22.},{6.,9.,44.});
    for (int32 I=0;I<10;++I) Box(Alloy,{54.,-249.+10.*I,55.},{42.,7.,5.});
    const FVector Die(54.,-112.,56.);
    Box(Slate,{63.,-112.,22.},{114.,106.,47.});
    Box(Alloy,{62.,-112.,47.},{118.,111.,9.});
    Box(Steel,{103.,-112.,99.},{29.,102.,126.});
    Box(Slate,{57.,-112.,164.},{133.,119.,32.});
    const double Stroke=Move(.19,.26)-Move(.37,.43);
    Box(Steel,{54.,-112.,139.-26.*Stroke},{30.,45.,75.});
    Box(Alloy,{54.,-112.,101.-26.*Stroke},{52.,64.,16.});
    for (double S:{-1.,1.})
    {
        Box(Steel,{13.,-112.+44.*S,101.},{15.,15.,102.});
        Box(Ready || Busy ? Amber : Steel,{4.,-112.+44.*S,104.},{4.,5.,84.});
    }
    for (int32 I=0;I<12;++I)
        Box(I+1<=P*12. ? Mint : Steel,{-10.,-145.+6.*I,166.},{5.,4.,12.*AquilaTune::Scale(AquilaTune::PortPress)});
    for (double S:{-1.,1.})
    {
        Box(Dark,{3.,-112.+S*44.,98.},{7.,17.,24.});
        Box(Alloy,{-2.,-112.+S*44.,98.},{4.,9.,9.});
        Box(Steel,{1.,-112.+S*36.,23.},{16.,27.,35.});
        for (int32 I=0;I<4;++I) Box(Dark,{-8.,-112.+S*36.,13.+7.*I},{3.,18.,3.});
    }
    if (Busy && P<.3)
    {
        for (int32 I=0;I<2;++I)
        {
            const double Y=FMath::Lerp(-235.-26.*I,-103.-18.*I,Move(.01,.19));
            Box(Steel,{54.,Y,63.},{28.,16.,13.});
            Box(Amber,{54.,Y,70.},{26.,7.,1.});
        }
        if (!Steady && P>.245)
            for (int32 I=0;I<16;++I)
            {
                const double A=FMath::Frac(P*9.+I*.177);
                const FVector Spark=Die+FVector(-25.-81.*A,(I-8)*A*9.,16.+80.*A-100.*A*A);
                Tools->Segment(I%2 ? White : Amber,Spark,Spark+FVector(-7.,0.,2.-5.*A),1.6);
            }
    }
    // Side transfer, then a straight drive. The wheels roll the travelled distance.
    const double Drive=Move(.49,.845)-Move(.936,1.)*.12;
    const FVector Bot(-65.,-141.+271.*Drive,1.);
    const FQuat Turn=FRotator(0.,90.,0.).Quaternion();
    if (!Gone && Hold.HasRobot(C::Hauler) && (Busy || Armed || Hold.Job!=0))
        AquilaDeckRobot::Draw([&](int32 Paint,FVector At,FVector Size,FQuat Q)
        {
            Metal(Paint,Bot+Turn.RotateVector(At*68.),Size*68.,Turn*Q);
        },Steady ? 0. : 24.*(Move(.32,.42)-Move(.45,.55)),Drive*271./9.25,true,false);
    const FVector Grip=Bot+Turn.RotateVector(FVector(.428,0.,.832)*68.);
    const FVector Socket(-27.,217.,87.);
    Box(Steel,{-8.,217.,34.},{66.,64.,66.});
    Box(Alloy,{-9.,217.,67.},{79.,72.,9.});
    Box(Slate,{1.,217.,85.},{19.,65.,47.});
    for (double S:{-1.,1.})
    {
        Box(Dark,{-41.,217.+S*23.,38.},{9.,13.,60.});
        Box(Loaded && !Gone ? Mint : Ice,{-46.,217.+S*23.,44.},{3.,4.,37.});
        Box(Steel,{-24.,217.+S*22.,88.},{32.,8.,37.});
    }
    // The same crewed fighter model used in orbit sits above its magazine jack.
    if (!Gone)
    {
        if (const auto* Hull=Tools->Craft[DeltaFighter].Get())
        {
            const FBox Bounds=Hull->GetBoundingBox();
            const FQuat AimShip=FRotator(3.,-121.,-9.).Quaternion();
            const double Scale=330./FMath::Max(1.,Bounds.GetSize().X);
            const FTransform Pose(AimShip,FVector(117.,194.,133.)-AimShip.RotateVector(Bounds.GetCenter()*Scale),FVector(Scale));
            Tools->Place(DeltaFighter,Pose);
            Tools->Place(DeltaPilot,Pose);
        }
        for (double S:{-1.,1.})
            Tools->Segment(Steel,{158.,194.+S*76.,1.},{138.,194.+S*48.,106.},19.);
        Tools->Segment(Alloy,Socket+FVector(29.,0.,0.),{65.,217.,121.},18.);
        Tools->Segment(Steel,{-13.,217.,102.},{28.,210.,129.},13.);
    }
    if (!Gone && (Loaded || (Busy && P>=.3)))
    {
        const double Slide=Move(.405,.49)-Move(.49,.56);
        // Telescoping feed fork retracts behind the robot. A second lift
        // catches the case before the robot backs away from the fighter.
        if (Slide>0.)
        {
            const FVector Foot(35.,-112.,39.);
            const FVector Tip=FMath::Lerp(Foot,Grip-FVector(0.,0.,18.),Slide);
            Tools->Segment(Steel,Foot,Tip,8.);
            Box(Alloy,Tip,{10.,24.,4.});
        }
        const FVector Tray=FMath::Lerp(Die+FVector(0.,0.,6.),Grip,Move(.405,.49));
        const FVector Pack=FMath::Lerp(Tray,Socket,Move(.845,.936));
        if (P>=.8)
        {
            const FVector Jack=FMath::Lerp(Socket,FMath::Lerp(FVector(-65.,188.,58.),Socket,Move(.845,.936)),Move(.8,.845));
            Tools->Segment(Steel,{-22.,217.,49.},Jack-FVector(0.,0.,19.),9.);
            Box(Alloy,Jack-FVector(0.,0.,18.),{29.,24.,4.});
        }
        Box(Slate,Pack,{30.,26.,30.});
        for (double S:{-1.,1.}) Box(Alloy,Pack+FVector(0.,0.,S*14.),{32.,28.,4.});
        for (int32 I=0;I<4;++I) Box(Loaded ? Mint : Amber,Pack+FVector(-16.,-9.+6.*I,0.),{3.,4.,20.});
    }
    // The three separate controls have inset readers. No order on inspection.
    auto Button=[&](int32 Key,double Y,int32 Kind,const FString& Hint,bool Lit)
    {
        const FVector At(-162.,Y,46.);
        Box(Slate,{-149.,Y,19.},{36.,58.,41.});
        Instrument(Key,At,31.,Kind,Hint,Lit,Front);
    };
    Button(CoreBack,-231.,D::Return,TEXT("Return to robot presses  [Esc]"),false);
    FString Mill=TEXT("Mill  /  12 heavy rounds");
    if (Fault) Mill+=TEXT("\nStorage unavailable.");
    else if (Busy)
    {
        Mill+=P<.2 ? TEXT("\nIron in transit.") : P<.49 ? TEXT("\nCutting the magazine.") : TEXT("\nHauler delivering.");
        Mill+=FString::Printf(TEXT("\n%.1f s until handoff"),Hold.WorkRemaining());
    }
    else if (Loaded) Mill+=TEXT("\nMagazine issued.");
    else
    {
        Mill+=Hold.Recipe(C::MagazineJob);
        if (!Hold.HasRobot(C::Scout) || !Hold.HasRobot(C::Hauler)) Mill+=TEXT("\nBuild both robots first.");
        else if (Hold.Job!=INDEX_NONE) Mill+=TEXT("\nWait for cargo.");
        else Mill+=Ready ? TEXT("\nSelect to start. 12 s.") : TEXT("\nOpen crates for iron.");
    }
    Button(CutMagazine,-96.,D::Magazine,Mill,Ready && !Fault);
    FString Ship=TEXT("Lead fighter");
    if (Fault) Ship+=TEXT("\nStorage unavailable.");
    else if (Gone) Ship+=TEXT("\nCrew deployed. Resume extraction.");
    else if (!Loaded) Ship+=Busy ? FString::Printf(TEXT("\nMagazine ready in %.1f s"),Hold.WorkRemaining()) : FString(TEXT("\nNeeds a magazine."));
    else if (Armed) Ship+=TEXT("\nCrew on next launch.\nSelect to stand down.");
    else if (Hold.Job!=INDEX_NONE) Ship+=TEXT("\nWait for cargo.");
    else Ship+=TEXT("\nAssign both next launch.\nFighter loss costs scout.\nShip loss costs both.\nOne magazine per trip.");
    Button(ArmFighter,167.,D::Fighter,Ship,Armed);
    for (int32 I=0;I<C::MagazineSize;++I)
        Box(Armed ? Mint : Loaded && !Gone ? Amber : Steel,{-168.,119.+8.6*I,8.},{8.,4.,7.});
    ShowReading();
    Tools->FinishFrame();
    for (int32 I=TextCount;I<Words.Num();++I) Words[I]->SetVisibility(false);
}
