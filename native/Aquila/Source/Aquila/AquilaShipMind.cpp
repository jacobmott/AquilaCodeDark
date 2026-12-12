#include "AquilaShipMind.h"
#include "AquilaSimulation.h"

const TCHAR* FAquilaShipMind::MoodName(bool Glacier) const
{
    using enum EAquilaShipFeeling;
    switch (Feeling)
    {
    case Hurt:     return Glacier ? TEXT("Watchful") : TEXT("Shaken");
    case Critical: return Glacier ? TEXT("Resolute") : TEXT("Afraid");
    case Ahead:    return Glacier ? TEXT("Confident") : TEXT("Excited");
    case Safe:     return Glacier ? TEXT("Reflective") : TEXT("Relieved");
    case Silent:   return TEXT("Signal lost");
    case Dying:    return Glacier ? TEXT("Protective · final transmission") : TEXT("Terrified · final transmission");
    default:       return Glacier ? TEXT("Attentive") : TEXT("Steady");
    }
}

const TCHAR* FAquilaShipMind::FeelingLine(bool Glacier) const
{
    using enum EAquilaShipFeeling;
    switch (Feeling)
    {
    case Hurt: return Glacier ? TEXT("I felt that through the deck. Give me a moment to steady myself.")
                              : TEXT("That hurt. Captain, can you still hear me?");
    case Critical: return Glacier ? TEXT("My hull is failing. You still have my attention, Captain.")
                                  : TEXT("Captain, I'm scared. I don't know how much more of this I can take.");
    case Ahead: return Glacier ? TEXT("They're losing ground. I think we can bring everyone home.")
                               : TEXT("Did you see that? We're getting the better of them!");
    case Safe: return Glacier ? TEXT("The firing has stopped. I'd like a little quiet with you.")
                              : TEXT("We made it. Oh, Captain. It's good to hear you again.");
    case Silent: return TEXT("");
    case Dying: return Glacier ? TEXT("Stay on this channel with me.") : TEXT("Captain, can you still hear me?");
    default: return Glacier ? TEXT("I'm listening, Captain. What are you thinking?")
                            : TEXT("I'm here, Captain. You've got my full attention.");
    }
}

void FAquilaShipMind::Say(FString Line)
{
    LastLine=MoveTemp(Line);
    ++LineNumber;
    QuietFor=8.;
}

void FAquilaShipMind::Observe(const FAquilaCampaign& C,bool Glacier,double Seconds)
{
    using enum EAquilaShipFeeling;
    if (Encounter!=C.EncounterGeneration)
    {
        *this=FAquilaShipMind{};
        Encounter=C.EncounterGeneration;
    }
    QuietFor=FMath::Max(0.,QuietFor-Seconds);
    if (C.DuelStats && C.DuelStats->Flight)
    {
        const auto& Helm=C.DuelStats->Flight->Helms[int32(Glacier)];
        if (Helm.Intent==EAquilaHelmIntent::ClearView || Helm.Intent==EAquilaHelmIntent::Shelter ||
            Helm.Intent==EAquilaHelmIntent::SeekOpening) LastManeuver=Helm;
    }
    const double Own=Glacier ? C.EnemyHull : C.Hull, Other=Glacier ? C.Hull : C.EnemyHull;
    auto Next=Steady;
    if (C.CoreFailing(Glacier)) Next=Dying;
    else if (Own<=0.) Next=Silent;
    else if (!C.HullPresent(!Glacier) && Encounter>0 && !C.Rounds.ContainsByPredicate([Glacier](const FAquilaRound& R){return R.bEnemy!=Glacier;}))
        Next=Safe;
    else if (C.bBattle)
    {
        if (Own<=(Feeling==Critical ? 32. : 25.)) Next=Critical;
        else if (Own<=(Feeling==Hurt ? 72. : 62.)) Next=Hurt;
        else if (Other>0. && Own-Other>=(Feeling==Ahead ? 14. : 23.) && Other<78.) Next=Ahead;
    }
    Feeling=Next;
    if (Next==Silent) { LastLine.Reset(); return; }
    const uint32 Bit=1u<<uint8(Next);
    if (Next!=Steady && !(Announced&Bit) && (QuietFor<=0. || Next==Critical || Next==Safe || Next==Dying))
    {
        Announced|=Bit;
        Say(FeelingLine(Glacier));
    }
}

void FAquilaShipMind::Answer(const FAquilaCampaign& C,bool Glacier,EAquilaShipQuestion Q)
{
    if (Feeling==EAquilaShipFeeling::Silent || Feeling==EAquilaShipFeeling::Dying) return;
    if (Q==EAquilaShipQuestion::Feeling) { Say(FeelingLine(Glacier)); return; }
    if (Q==EAquilaShipQuestion::Reassure)
    {
        const bool Worried=Feeling==EAquilaShipFeeling::Hurt || Feeling==EAquilaShipFeeling::Critical;
        if (bReassured) Say(Glacier ? TEXT("I remember. Stay on this channel with me.") : TEXT("Still with me. Thank you."));
        else if (Worried) Say(Glacier ? TEXT("I hear you. It helps to have someone here.") : TEXT("Thank you. I'm still scared, but I can hear you."));
        else Say(Glacier ? TEXT("Then stay a while. I like the company.") : TEXT("I'm glad it's you out there, Captain."));
        bReassured=true;
        return;
    }
    using enum EAquilaHelmIntent;
    const bool Flying=C.DuelStats && C.DuelStats->Flight;
    if (!Flying && C.DuelStats) { Say(TEXT("My helm is holding still for this comparison.")); return; }
    const auto Intent=LastManeuver ? LastManeuver->Intent : Flying ? C.DuelStats->Flight->Helms[int32(Glacier)].Intent : Hold;
    switch (Intent)
    {
    case ClearView: Say(Glacier ? TEXT("My deck was in the way. I turned to give the guns a clear view.")
                                 : TEXT("My own hull was blocking my guns. I turned to give them a view.")); break;
    case Shelter: Say(LastManeuver && LastManeuver->Mount!=INDEX_NONE ?
        TEXT("They hit a turret that could still fire. I turned that side away to protect it.") :
        TEXT("They hit my hull there. I turned the damaged side away.")); break;
    case SeekOpening: Say(TEXT("I saw where their hull was hit. I turned to get a view of the opening.")); break;
    case GiveRoom: Say(TEXT("We were getting too close. I opened the distance between us.")); break;
    case Withdraw: Say(TEXT("I was making room to withdraw.")); break;
    case Coast: Say(TEXT("I was coasting on my existing course.")); break;
    case Hold: Say(Flying ? TEXT("I was braking to hold position.") : TEXT("I haven't recorded a combat turn this encounter.")); break;
    default: Say(TEXT("I was keeping our distance while we circled.")); break;
    }
}
