#include "AquilaContentCommandlet.h"
#include "AquilaShipMaterials.h"
#include "AquilaTurretMeshes.h"
#include "AquilaHullLayout.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionSine.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionPreSkinnedPosition.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionCameraPositionWS.h"
#include "Materials/MaterialExpressionTransformPosition.h"
#include "Materials/MaterialExpressionTwoSidedSign.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionSceneDepth.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
bool PrepareCarrierInstanceMaterials()
{
    for (bool Glacier : {false,true})
    {
        const TCHAR* Ship=Glacier ? TEXT("Glacier") : TEXT("Delta");
        TArray<UMaterialInterface*> Finishes;
        // The spare armor panels are instanced only after the first plate wears through.
        const FString HullPath=AquilaHulls::ReviewedPath(Glacier);
        if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(HullPath)))
        {
            const auto* Hull=LoadObject<UStaticMesh>(nullptr,*HullPath);
            if (!Hull) return false;
            const int32 Slot=Hull->GetMaterialIndex(TEXT("Armor"));
            if (Slot!=INDEX_NONE) Finishes.Add(Hull->GetMaterial(Slot));
        }
        const FString Path=FString::Printf(TEXT("/Game/Foundation/CarrierRig/%s/%sFracture/StaticMeshes/ChipA0"),Ship,Ship);
        if (FPackageName::DoesPackageExist(Path))
        {
            const UStaticMesh* Chip=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".ChipA0")));
            if (!Chip) return false;
            for (const auto& Slot : Chip->GetStaticMaterials()) Finishes.AddUnique(Slot.MaterialInterface.Get());
        }
        for (UMaterialInterface* Material : Finishes)
        {
            if (!Material) return false;
            if (Material->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes)) continue;
            Material->SetMaterialUsage(MATUSAGE_InstancedStaticMeshes);
            Material->PostEditChange();
            UPackage* Package=Material->GetPackage();
            Package->MarkPackageDirty();
            FSavePackageArgs Args;
            Args.TopLevelFlags=RF_Public|RF_Standalone;
            const FString Filename=FPackageName::LongPackageNameToFilename(Package->GetName(),TEXT(".uasset"));
            if (!UPackage::SavePackage(Package,Material,*Filename,Args)) return false;
            UE_LOG(LogTemp,Display,TEXT("Prepared instanced carrier finish: %s"),*Material->GetPathName());
        }
    }
    return true;
}

bool BuildCombatMaterial(UMaterial* Material, const FString& Name)
{
    const bool bEnergy = Name == TEXT("M_CarrierEnergy");
    const bool bImpact = Name == TEXT("M_ImpactVolume");
    const bool bVent = Name == TEXT("M_DamageVent");
    const bool bEngine = Name == TEXT("M_EnginePlume");
    const bool bVolume = bImpact || bVent || bEngine;
    const bool bRim = Name == TEXT("M_TornMetalHeat");
    const bool bShield = Name == TEXT("M_ShieldContact") || Name == TEXT("M_HullShield");
    Material->BlendMode = bRim ? BLEND_Opaque : bEnergy || bVolume ? BLEND_AlphaComposite : BLEND_Additive;
    Material->TwoSided = bShield || bVolume || Name == TEXT("M_CombatBurst");
    // The exit face can be behind plating. The impact shader clips its ray to opaque scene depth.
    Material->bDisableDepthTest = bVolume;
    Material->SetShadingModel(bRim ? MSM_DefaultLit : MSM_Unlit);
    auto* Shader = NewObject<UMaterialExpressionCustom>(Material);
    const FString Source = FPaths::ProjectDir() / TEXT("Shaders") / (Name + TEXT(".ush"));
    if (!FFileHelper::LoadFileToString(Shader->Code, *Source))
    {
        UE_LOG(LogTemp, Error, TEXT("Missing Aquila combat material source: %s"), *Source);
        return false;
    }
    Shader->OutputType = bEnergy || bVolume ? CMOT_Float4 : CMOT_Float3;
    Shader->Description = Name;
    Shader->Inputs.Reset();
    auto Input = [&](FName Pin, UMaterialExpression* Expression)
    {
        Material->GetExpressionCollection().AddExpression(Expression);
        auto& Slot = Shader->Inputs.AddDefaulted_GetRef();
        Slot.InputName = Pin;
        Slot.Input.Connect(0, Expression);
    };
    auto Vector = [&](FName Pin)
    {
        auto* Parameter = NewObject<UMaterialExpressionVectorParameter>(Material);
        Parameter->ParameterName = Pin;
        Input(Pin, Parameter);
    };
    auto DamageSettings = [&]()
    {
        auto* Settings=NewObject<UMaterialExpressionVectorParameter>(Material);
        Settings->ParameterName=TEXT("DamageSettings");
        Settings->bUseCustomPrimitiveData=true;
        Settings->PrimitiveDataIndex=0;
        Input(TEXT("Settings"),Settings);
    };
    if (bShield)
    {
        FString Passage;
        if (!FFileHelper::LoadFileToString(Passage, *(FPaths::ProjectDir() / TEXT("Shaders/ShieldPassage.ush")))) return false;
        Shader->Code = Passage + TEXT("\n") + Shader->Code;
        Input(TEXT("PositionWS"), NewObject<UMaterialExpressionWorldPosition>(Material));
        Input(TEXT("FaceSign"), NewObject<UMaterialExpressionTwoSidedSign>(Material));
        for (FName Pin : {FName(TEXT("PassA")), FName(TEXT("PassB")), FName(TEXT("PassC"))}) Vector(Pin);
        auto* Ages = NewObject<UMaterialExpressionVectorParameter>(Material);
        Ages->ParameterName = TEXT("PassAges");
        Ages->DefaultValue = FLinearColor::White;
        Input(TEXT("PassAges"), Ages);
        auto* Radius = NewObject<UMaterialExpressionScalarParameter>(Material);
        Radius->ParameterName = TEXT("PassRadius");
        Radius->DefaultValue = 32.f;
        Input(TEXT("PassRadius"), Radius);
    }
    if (bRim)
    {
        Material->GetEditorOnlyData()->BaseColor.Constant=FLinearColor(.59f,.63f,.66f).ToFColorSRGB();
        Material->GetEditorOnlyData()->BaseColor.UseConstant=true;
        Material->GetEditorOnlyData()->Metallic.Constant=.68f;
        Material->GetEditorOnlyData()->Metallic.UseConstant=true;
        Material->GetEditorOnlyData()->Roughness.Constant=.32f;
        Material->GetEditorOnlyData()->Roughness.UseConstant=true;
        auto* Position=NewObject<UMaterialExpressionPreSkinnedPosition>(Material);
        Material->GetExpressionCollection().AddExpression(Position);
        auto* Local=NewObject<UMaterialExpressionVertexInterpolator>(Material);
        Local->Input.Connect(0,Position);
        Input(TEXT("Local"),Local);
        DamageSettings();
    }
    else if (bEnergy)
    {
        auto* Local = NewObject<UMaterialExpressionVertexInterpolator>(Material);
        auto* Position = NewObject<UMaterialExpressionPreSkinnedPosition>(Material);
        Material->GetExpressionCollection().AddExpression(Position);
        Local->Input.Connect(0, Position);
        Input(TEXT("Local"), Local);
        Input(TEXT("NormalWS"), NewObject<UMaterialExpressionPixelNormalWS>(Material));
        Input(TEXT("ViewWS"), NewObject<UMaterialExpressionCameraVectorWS>(Material));
        auto* Tint = NewObject<UMaterialExpressionVectorParameter>(Material);
        Tint->ParameterName = TEXT("FamilyTint");
        Tint->bUseCustomPrimitiveData = true;
        Tint->PrimitiveDataIndex = 0;
        Input(TEXT("Tint"), Tint);
        const FName Pins[] = {TEXT("Style"),TEXT("Phase"),TEXT("Side"),TEXT("Seed")};
        for (int32 I=0;I<UE_ARRAY_COUNT(Pins);++I)
        {
            auto* Value=NewObject<UMaterialExpressionScalarParameter>(Material);
            Value->ParameterName=Pins[I];
            Value->bUseCustomPrimitiveData=true;
            Value->PrimitiveDataIndex=4+I;
            Input(Pins[I],Value);
        }
    }
    else if (Name == TEXT("M_ShieldContact"))
    {
        auto* Position = NewObject<UMaterialExpressionPreSkinnedPosition>(Material);
        Material->GetExpressionCollection().AddExpression(Position);
        auto* Local = NewObject<UMaterialExpressionVertexInterpolator>(Material);
        Local->Input.Connect(0, Position);
        Input(TEXT("SpherePosition"), Local);
        for (FName Pin : {FName(TEXT("Axes")), FName(TEXT("Eye")), FName(TEXT("HitA")), FName(TEXT("HitB")), FName(TEXT("HitC"))})
            Vector(Pin);
        auto* IdleGain = NewObject<UMaterialExpressionScalarParameter>(Material);
        IdleGain->ParameterName = TEXT("IdleGain");
        IdleGain->DefaultValue = 1;
        Input(TEXT("IdleGain"), IdleGain);

    }
    else if (Name == TEXT("M_HullShield"))
    {
        Input(TEXT("NormalWS"), NewObject<UMaterialExpressionPixelNormalWS>(Material));
        Input(TEXT("ViewWS"), NewObject<UMaterialExpressionCameraVectorWS>(Material));
        Input(TEXT("UV"), NewObject<UMaterialExpressionTextureCoordinate>(Material));
        for (FName Pin : {FName(TEXT("HitA")), FName(TEXT("HitB")), FName(TEXT("HitC")), FName(TEXT("Ages"))}) Vector(Pin);
        auto* Reach = NewObject<UMaterialExpressionScalarParameter>(Material);
        Reach->ParameterName = TEXT("Reach");
        Reach->DefaultValue = 750;
        Input(TEXT("Reach"), Reach);
    }
    else
    {
        if (bVolume)
        {
            auto VertexValue = [&](FName Pin, UMaterialExpression* Value)
            {
                Material->GetExpressionCollection().AddExpression(Value);
                auto* Varying = NewObject<UMaterialExpressionVertexInterpolator>(Material);
                Varying->Input.Connect(0, Value);
                Input(Pin, Varying);
            };
            VertexValue(TEXT("SpherePosition"), NewObject<UMaterialExpressionPreSkinnedPosition>(Material));
            auto* Camera = NewObject<UMaterialExpressionCameraPositionWS>(Material);
            Material->GetExpressionCollection().AddExpression(Camera);
            auto* LocalEye = NewObject<UMaterialExpressionTransformPosition>(Material);
            LocalEye->TransformSourceType = TRANSFORMPOSSOURCE_World;
            LocalEye->TransformType = TRANSFORMPOSSOURCE_Instance;
            LocalEye->Input.Connect(0, Camera);
            VertexValue(TEXT("EyePosition"), LocalEye);
            Input(TEXT("FaceSign"), NewObject<UMaterialExpressionTwoSidedSign>(Material));
            Input(TEXT("ExitDepth"), NewObject<UMaterialExpressionPixelDepth>(Material));
            Input(TEXT("OpaqueDepth"), NewObject<UMaterialExpressionSceneDepth>(Material));
        }
        else Input(TEXT("UV"), NewObject<UMaterialExpressionTextureCoordinate>(Material));
        if (bVent || bEngine) DamageSettings();
        else
        {
            auto* Data = NewObject<UMaterialExpressionPerInstanceCustomData3Vector>(Material);
            Data->DataIndex = 0;
            Material->GetExpressionCollection().AddExpression(Data);
            auto* Varying = NewObject<UMaterialExpressionVertexInterpolator>(Material);
            Varying->Input.Connect(0, Data);
            Input(TEXT("Settings"), Varying);
        }
    }
    if (Name == TEXT("M_ShieldContact") || Name == TEXT("M_HullShield"))
    {
        auto* Strength = NewObject<UMaterialExpressionScalarParameter>(Material);
        Strength->ParameterName = TEXT("ShellStrength");
        Strength->DefaultValue = 1;
        Material->GetExpressionCollection().AddExpression(Strength);
        Material->GetEditorOnlyData()->Opacity.Connect(0, Strength);
    }
    Material->GetExpressionCollection().AddExpression(Shader);
    if (bEnergy || bVolume)
    {
        auto Channels=[&](bool Alpha)
        {
            auto* Mask=NewObject<UMaterialExpressionComponentMask>(Material);
            Mask->Input.Connect(0,Shader);
            Mask->R=Mask->G=Mask->B=!Alpha;
            Mask->A=Alpha;
            Material->GetExpressionCollection().AddExpression(Mask);
            return Mask;
        };
        Material->GetEditorOnlyData()->EmissiveColor.Connect(0,Channels(false));
        Material->GetEditorOnlyData()->Opacity.Connect(0,Channels(true));
    }
    else Material->GetEditorOnlyData()->EmissiveColor.Connect(0, Shader);
    Material->GetEditorOnlyData()->Opacity.Constant = 1;
    return true;
}
}

bool BuildAquilaBoardingMesh();

int32 UAquilaContentCommandlet::Main(const FString& Params)
{
    const bool bEnergyOnly=FParse::Param(*Params,TEXT("EnergyMaterialOnly"));
    const bool bImpactOnly=FParse::Param(*Params,TEXT("ImpactMaterialOnly"));
    const bool bDamageOnly=FParse::Param(*Params,TEXT("DamageMaterialsOnly"));
    const bool bShieldOnly=FParse::Param(*Params,TEXT("ShieldMaterialsOnly"));
    const bool bEngineOnly=FParse::Param(*Params,TEXT("EngineMaterialOnly"));
    const bool bBurstOnly=FParse::Param(*Params,TEXT("BurstMaterialOnly"));
    const bool bSelective=bEnergyOnly || bImpactOnly || bDamageOnly || bShieldOnly || bEngineOnly || bBurstOnly;
    const bool bCombatOnly=bSelective || FParse::Param(*Params,TEXT("CombatMaterialsOnly"));
    if ((!bSelective || bImpactOnly) && !PrepareCarrierInstanceMaterials()) return 1;
    FString Library = FPlatformMisc::GetEnvironmentVariable(TEXT("AQUILA_SHIP_FINISHES"));
    if (Library.IsEmpty())
        Library = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../../../asset-pipeline/Assets/AssetPipelineLab/Aquila_Research_Battleships/R003"));
    if (!bCombatOnly && !PrepareAquilaShipMaterials(Library)) return 1;
    // Generated local assets have authored source here. No texture or binary assets enter Git.
    const TCHAR* Names[] = { TEXT("M_Hull"), TEXT("M_Glow"), TEXT("M_Planet"), TEXT("M_ShieldContact"), TEXT("M_CombatBurst"), TEXT("M_HullShield"), TEXT("M_CarrierEnergy"), TEXT("M_ImpactVolume"), TEXT("M_DamageVent"), TEXT("M_TornMetalHeat"), TEXT("M_EnginePlume") };
    for (int32 Kind = 0; Kind < UE_ARRAY_COUNT(Names); ++Kind)
    {
        const bool bGlow = Kind == 1;
        const FString Name = Names[Kind];
        if (bCombatOnly && Kind<3) continue;
        if (bSelective && !(bBurstOnly && Name==TEXT("M_CombatBurst")) &&
            !(bShieldOnly && (Name==TEXT("M_ShieldContact") || Name==TEXT("M_HullShield"))) &&
            !(bEngineOnly && Name==TEXT("M_EnginePlume")) && !(bEnergyOnly && Name==TEXT("M_CarrierEnergy")) && !(bImpactOnly && Name==TEXT("M_ImpactVolume")) &&
            !(bDamageOnly && (Name==TEXT("M_DamageVent") || Name==TEXT("M_TornMetalHeat")))) continue;
        const FString Path = TEXT("/Game/Foundation/") + Name;
        UPackage* Package = CreatePackage(*Path);
        Package->FullyLoad();
        UMaterial* Material = FindObject<UMaterial>(Package, *Name);
        if (!Material) Material = NewObject<UMaterial>(Package, *Name, RF_Public | RF_Standalone);
        Material->GetExpressionCollection().Empty();
        if (Kind >= 3)
        {
            if (!BuildCombatMaterial(Material, Name)) return 1;
        }
        else
        {
            Material->SetShadingModel(bGlow ? MSM_Unlit : MSM_DefaultLit);
            auto* Color = NewObject<UMaterialExpressionVectorParameter>(Material);
            Color->ParameterName = TEXT("Color");
            Color->DefaultValue = FLinearColor(0.16f, 0.24f, 0.32f);
            Material->GetExpressionCollection().AddExpression(Color);
            if (bGlow)
            {
                auto* Strength = NewObject<UMaterialExpressionScalarParameter>(Material);
                Strength->ParameterName = TEXT("Glow");
                Strength->DefaultValue = 2;
                Material->GetExpressionCollection().AddExpression(Strength);
                auto* Multiply = NewObject<UMaterialExpressionMultiply>(Material);
                Multiply->A.Connect(0, Color);
                Multiply->B.Connect(0, Strength);
                Material->GetExpressionCollection().AddExpression(Multiply);
                Material->GetEditorOnlyData()->EmissiveColor.Connect(0, Multiply);
            }
            else
            {
                Material->GetEditorOnlyData()->BaseColor.Connect(0, Color);
                Material->GetEditorOnlyData()->Roughness.Constant = 0.72f;
                Material->GetEditorOnlyData()->Metallic.Constant = 0.35f;
            }
            if (Kind == 2)
            {
                // Two sine waves make a cheap stylized gas-world backdrop, without texture downloads or heavy noise.
                auto* UV = NewObject<UMaterialExpressionTextureCoordinate>(Material);
                UV->UTiling = 3; UV->VTiling = 14;
                auto* U = NewObject<UMaterialExpressionComponentMask>(Material);
                U->Input.Connect(0, UV); U->R=true; U->G=false;
                auto* V = NewObject<UMaterialExpressionComponentMask>(Material);
                V->Input.Connect(0, UV); V->R=false; V->G=true;
                auto* Wave = NewObject<UMaterialExpressionSine>(Material);
                Wave->Input.Connect(0,U);
                auto* Distortion = NewObject<UMaterialExpressionMultiply>(Material);
                Distortion->A.Connect(0,Wave); Distortion->ConstB=0.35f;
                auto* Latitude = NewObject<UMaterialExpressionAdd>(Material);
                Latitude->A.Connect(0,V); Latitude->B.Connect(0,Distortion);
                auto* Bands = NewObject<UMaterialExpressionSine>(Material);
                Bands->Input.Connect(0,Latitude);
                auto* Warm = NewObject<UMaterialExpressionVectorParameter>(Material);
                Warm->ParameterName=TEXT("Clouds"); Warm->DefaultValue=FLinearColor(0.16f,0.38f,0.46f);
                Color->DefaultValue=FLinearColor(0.018f,0.065f,0.13f);
                auto* Blend = NewObject<UMaterialExpressionLinearInterpolate>(Material);
                Blend->A.Connect(0,Color); Blend->B.Connect(0,Warm); Blend->Alpha.Connect(0,Bands);
                for (UMaterialExpression* E : TArray<UMaterialExpression*>{UV,U,V,Wave,Distortion,Latitude,Bands,Warm,Blend})
                    Material->GetExpressionCollection().AddExpression(E);
                Material->GetEditorOnlyData()->BaseColor.Connect(0,Blend);
                Material->GetEditorOnlyData()->Metallic.Constant=0;
                Material->GetEditorOnlyData()->Roughness.Constant=1;
            }
        }
        Material->SetMaterialUsage(MATUSAGE_InstancedStaticMeshes);
        Material->PostEditChange();
        Package->MarkPackageDirty();
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        Args.SaveFlags = SAVE_None;
        if (!UPackage::SavePackage(Package, Material, *FPackageName::LongPackageNameToFilename(Path, TEXT(".uasset")), Args))
        {
            UE_LOG(LogTemp, Error, TEXT("Aquila failed to save generated material: %s"), *Path);
            return 1;
        }
        UE_LOG(LogTemp, Display, TEXT("Aquila content generated: %s"), *Path);
    }
    return bCombatOnly || (BuildAquilaTurretMeshes() && BuildAquilaBoardingMesh()) ? 0 : 1;
}
