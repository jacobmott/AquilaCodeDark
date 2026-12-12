# Unreal agent skills

December 12, 2026 · Launcher 5.9.0 · CL 61469031 · [Build, plugin fingerprint and sources](VALIDATION_REPORT.md)

Read the current list from ToolsetRegistry.AgentSkillToolset.ListSkills. Pass selected returned keys to GetSkills in skillPaths. Use the live instructions before unfamiliar work. A skill grants no permission to run tools, simulate input or change assets.

All listed keys returned instructions through GetSkills. Load hints use the registered names. Read the live detail for prerequisites. The service supplies no formal dependency list. Only exact registry names found in instructions appear below. These references can be optional. Check the relevant schema before use. An empty reference list means requirements are unknown.

Source paths use the engine directory. PCG exposes both Markdown and C++ wrapper keys. Engine skills for unattended runs, build diagnosis, log triage and trimming appear under /Skills/Engine/. Project-local Unreal skill roots were empty. Repository assistant skills are separate.

| Live key | Source | When to load | Tool or toolset references |
| --- | --- | --- | --- |
| /AnimationAssistantToolset/Python/animation_toolset/skills/director_PY.SequencerDirectorSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/director.py | Sequencer Director | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_anim_tools_PY.SequencerAnimToolsSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_anim_tools.py | Sequencer Anim Tools | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_bindings_PY.SequencerBindingsSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_bindings.py | Sequencer Bindings | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_camera_PY.SequencerCameraSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_camera.py | Sequencer Camera | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_control_rig_PY.SequencerControlRigSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_control_rig.py | Sequencer Control Rig | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_core_PY.SequencerCoreSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_core.py | Sequencer Core | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_gameplay_PY.SequencerGameplaySkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_gameplay.py | Sequencer Gameplay | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_import_export_PY.SequencerImportExportSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_import_export.py | Sequencer Import Export | unspecified |
| /AnimationAssistantToolset/Python/animation_toolset/skills/sequencer_keyframing_PY.SequencerKeyframingSkill | Python · Plugins/Experimental/Toolsets/AnimationAssistantToolset/Content/Python/animation_toolset/skills/sequencer_keyframing.py | Sequencer Keyframing | unspecified |
| /EditorToolset/Python/editor_toolset/skills/analyze_widget_navigation_PY.AnalyzeWidgetNavigationSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/analyze_widget_navigation.py | Analyze Widget Navigation | UMGEditor.WidgetBlueprintEditorSubsystem |
| /EditorToolset/Python/editor_toolset/skills/blueprint_basics_PY.BlueprintBasicsSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/blueprint_basics.py | Blueprint Basics | unspecified |
| /EditorToolset/Python/editor_toolset/skills/create_editor_utility_widget_PY.CreateEditorUtilityWidgetSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/create_editor_utility_widget.py | Create Editor Utility Widget | UMGEditor.WidgetBlueprintEditorSubsystem |
| /EditorToolset/Python/editor_toolset/skills/debug_runtime_ui_bug_PY.DebugRuntimeUIBugSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/debug_runtime_ui_bug.py | Debug Runtime UI Bug | unspecified |
| /EditorToolset/Python/editor_toolset/skills/default_outdoor_lighting_PY.DefaultOutdoorLightingSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/default_outdoor_lighting.py | Default Outdoor Lighting | unspecified |
| /EditorToolset/Python/editor_toolset/skills/diffing_PY.DiffingSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/diffing.py | Diffing | unspecified |
| /EditorToolset/Python/editor_toolset/skills/material_basics_PY.MaterialBasicsSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/material_basics.py | Material Basics | unspecified |
| /EditorToolset/Python/editor_toolset/skills/placing_actors_PY.PlacingActorsSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/placing_actors.py | Placing Actors | unspecified |
| /EditorToolset/Python/editor_toolset/skills/source_control_PY.SourceControlSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/source_control.py | Source Control | unspecified |
| /EditorToolset/Python/editor_toolset/skills/umg_basics_PY.UMGBasicsSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/umg_basics.py | UMG Basics | unspecified |
| /EditorToolset/Python/editor_toolset/skills/unreal_skill_best_practices_PY.UnrealSkillBestPracticesSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/unreal_skill_best_practices.py | Unreal Skill Best Practices | unspecified |
| /EditorToolset/Python/editor_toolset/skills/widget_animation_PY.WidgetAnimationSkill | Python · Plugins/Experimental/Toolsets/EditorToolset/Content/Python/editor_toolset/skills/widget_animation.py | Widget Animation | unspecified |
| /MVVMToolset/Python/mvvm_toolset/skills/widget_binding_PY.MVVMWidgetBindingSkill | Python · Plugins/Experimental/Toolsets/MVVMToolset/Content/Python/mvvm_toolset/skills/widget_binding.py | MVVM Widget Binding | unspecified |
| /MetaSoundToolset/Python/metasound_toolset/skills/fundamentals_PY.MetaSoundFundamentalsSkill | Python · Plugins/Experimental/Toolsets/MetaSoundToolset/Content/Python/metasound_toolset/skills/fundamentals.py | Meta Sound Fundamentals | unspecified |
| /MetaSoundToolset/Python/metasound_toolset/skills/paged_graphs_PY.MetaSoundPagedGraphsSkill | Python · Plugins/Experimental/Toolsets/MetaSoundToolset/Content/Python/metasound_toolset/skills/paged_graphs.py | Meta Sound Paged Graphs | unspecified |
| /MetaSoundToolset/Python/metasound_toolset/skills/performance_PY.MetaSoundPerformanceSkill | Python · Plugins/Experimental/Toolsets/MetaSoundToolset/Content/Python/metasound_toolset/skills/performance.py | Meta Sound Performance | unspecified |
| /MetaSoundToolset/Python/metasound_toolset/skills/presets_PY.MetaSoundPresetSkill | Python · Plugins/Experimental/Toolsets/MetaSoundToolset/Content/Python/metasound_toolset/skills/presets.py | Meta Sound Preset | unspecified |
| /MetaSoundToolset/Python/metasound_toolset/skills/recipes_PY.MetaSoundRecipesSkill | Python · Plugins/Experimental/Toolsets/MetaSoundToolset/Content/Python/metasound_toolset/skills/recipes.py | Meta Sound Recipes | unspecified |
| /MetaSoundToolset/Python/metasound_toolset/skills/trigger_topology_PY.MetaSoundTriggerTopologySkill | Python · Plugins/Experimental/Toolsets/MetaSoundToolset/Content/Python/metasound_toolset/skills/trigger_topology.py | Meta Sound Trigger Topology | unspecified |
| /MetaSoundToolset/Python/metasound_toolset/skills/workflows_PY.MetaSoundWorkflowsSkill | Python · Plugins/Experimental/Toolsets/MetaSoundToolset/Content/Python/metasound_toolset/skills/workflows.py | Meta Sound Workflows | unspecified |
| /MovieRenderPipelineToolset/Python/movie_render_pipeline_toolset/skills/movie_render_graph_PY.MovieRenderGraphSkill | Python · Plugins/Experimental/Toolsets/MovieRenderPipelineToolset/Content/Python/movie_render_pipeline_toolset/skills/movie_render_graph.py | Movie Render Graph | unspecified |
| /MovieRenderPipelineToolset/Python/movie_render_pipeline_toolset/skills/movie_render_queue_PY.MovieRenderQueueSkill | Python · Plugins/Experimental/Toolsets/MovieRenderPipelineToolset/Content/Python/movie_render_pipeline_toolset/skills/movie_render_queue.py | Movie Render Queue | unspecified |
| /NiagaraToolsets/Python/skills/blueprint_interop_PY.NiagaraBlueprintInteropSkill | Python · Plugins/Experimental/Toolsets/NiagaraToolsets/Content/Python/skills/blueprint_interop.py | Niagara Blueprint Interop | unspecified |
| /NiagaraToolsets/Python/skills/cleanup_PY.NiagaraCleanupSkill | Python · Plugins/Experimental/Toolsets/NiagaraToolsets/Content/Python/skills/cleanup.py | Niagara Cleanup | unspecified |
| /NiagaraToolsets/Python/skills/custom_hlsl_PY.NiagaraCustomHLSLSkill | Python · Plugins/Experimental/Toolsets/NiagaraToolsets/Content/Python/skills/custom_hlsl.py | Niagara Custom HLSL | unspecified |
| /NiagaraToolsets/Python/skills/fundamentals_PY.NiagaraFundamentalsSkill | Python · Plugins/Experimental/Toolsets/NiagaraToolsets/Content/Python/skills/fundamentals.py | Niagara Fundamentals | unspecified |
| /NiagaraToolsets/Python/skills/level_placement_PY.NiagaraLevelPlacementSkill | Python · Plugins/Experimental/Toolsets/NiagaraToolsets/Content/Python/skills/level_placement.py | Niagara Level Placement | unspecified |
| /NiagaraToolsets/Python/skills/optimization_PY.NiagaraOptimizationSkill | Python · Plugins/Experimental/Toolsets/NiagaraToolsets/Content/Python/skills/optimization.py | Niagara Optimization | unspecified |
| /NiagaraToolsets/Python/skills/renderers_PY.NiagaraRenderersSkill | Python · Plugins/Experimental/Toolsets/NiagaraToolsets/Content/Python/skills/renderers.py | Niagara Renderers | unspecified |
| /PCGToolset/Skills/Skill_InstantLevelOperations.Skill_InstantLevelOperations_C | Blueprint · PCGToolset plugin content | Instant Level Operations | unspecified |
| /PCGToolset/Skills/Skill_PCGAssetZoo.Skill_PCGAssetZoo_C | Blueprint · PCGToolset plugin content | PCG Asset Zoo | unspecified |
| /PCGToolset/Skills/Skill_PCGBiomeCore.Skill_PCGBiomeCore_C | Blueprint · PCGToolset plugin content | PCG Biome Core | unspecified |
| /PCGToolset/Skills/Skill_PCGBiomeCoreRefinement.Skill_PCGBiomeCoreRefinement_C | Blueprint · PCGToolset plugin content | PCG Biome Core Refinement | unspecified |
| /PCGToolset/Skills/Skill_PCGGraphGeneration.Skill_PCGGraphGeneration_C | Blueprint · PCGToolset plugin content | PCG Graph Generation | unspecified |
| /PCGToolset/Skills/Skill_PCGInstancingOnMeshActor.Skill_PCGInstancingOnMeshActor_C | Blueprint · PCGToolset plugin content | PCG Instancing On Mesh Actor | unspecified |
| /PCGToolset/Skills/Skill_PCGMeshPartition.Skill_PCGMeshPartition_C | Blueprint · PCGToolset plugin content | PCG Mesh Partition | unspecified |
| /PCGToolset/Skills/Skill_PCGShapeGrammarDefinition.Skill_PCGShapeGrammarDefinition_C | Blueprint · PCGToolset plugin content | PCG Shape Grammar Definition | unspecified |
| /Script/ChaosClothAssetToolset.ChaosClothAssetConversionSkill | C++ · Plugins/Experimental/Toolsets/ChaosClothAssetToolset/Source/ChaosClothAssetToolset/Private/ChaosClothAsset/ChaosClothAssetConversionSkill.h | Chaos Cloth Asset Conversion | unspecified |
| /Script/DataflowAgent.DataflowGraphEditingSkill | C++ · Plugins/Experimental/Toolsets/DataflowAgent/Source/DataflowAgent/Public/DataflowAgentSkills.h | Dataflow Graph Editing | unspecified |
| /Script/MutableAgentSkills.MutableGraphEditingSkill | C++ · Plugins/Experimental/Toolsets/MutableAgentSkills/Source/MutableAgentSkills/Private/MutableAgentSkills.h | Mutable Graph Editing | CustomizableObjectEditor.CustomizableObjectScriptingSubsystem |
| /Script/PCGToolset.PCGInspectDebugSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Inspect Debug | unspecified |
| /Script/PCGToolset.PCGLandscapeGrassSetupSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Landscape Grass Setup | unspecified |
| /Script/PCGToolset.PCGLandscapeGrassValidationSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Landscape Grass Validation | unspecified |
| /Script/PCGToolset.PCGManualEditSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Manual Edit | unspecified |
| /Script/PCGToolset.PCGMeshTerrainGrassSetupSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Mesh Terrain Grass Setup | unspecified |
| /Script/PCGToolset.PCGMeshTerrainGrassValidationSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Mesh Terrain Grass Validation | unspecified |
| /Script/PCGToolset.PCGPerformanceSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Performance | unspecified |
| /Script/PCGToolset.PCGRuntimeGenerationLowEndDevicesSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Runtime Generation Low End Devices | unspecified |
| /Script/PCGToolset.PCGRuntimeGenerationSetupSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Runtime Generation Setup | unspecified |
| /Script/PCGToolset.PCGRuntimeGenerationValidationSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG Runtime Generation Validation | unspecified |
| /Script/PCGToolset.PCGSkill | C++ · Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCG | unspecified |
| /Script/SceneCaptureToolset.SceneCaptureDiagnosticsSkill | C++ · Plugins/Experimental/Toolsets/SceneCaptureToolset/Source/SceneCaptureToolset/Private/SceneCaptureDiagnosticsSkill.h | Scene Capture Diagnostics | unspecified |
| /Skills/Engine/unreal-build-diagnosis | Markdown · Extras/AgentTools/Skills/unreal-build-diagnosis/SKILL.md | unreal build diagnosis | unspecified |
| /Skills/Engine/unreal-headless-run | Markdown · Extras/AgentTools/Skills/unreal-headless-run/SKILL.md | unreal headless run | unspecified |
| /Skills/Engine/unreal-log-triage | Markdown · Extras/AgentTools/Skills/unreal-log-triage/SKILL.md | unreal log triage | unspecified |
| /Skills/Engine/unreal-trim | Markdown · Extras/AgentTools/Skills/unreal-trim/SKILL.md | unreal trim | unspecified |
| /Skills/Engine/unreal-trim/code | Markdown · Extras/AgentTools/Skills/unreal-trim/code/SKILL.md | unreal trim code | unspecified |
| /Skills/Engine/unreal-trim/content | Markdown · Extras/AgentTools/Skills/unreal-trim/content/SKILL.md | unreal trim content | unspecified |
| /Skills/Engine/unreal-trim/delivery | Markdown · Extras/AgentTools/Skills/unreal-trim/delivery/SKILL.md | unreal trim delivery | unspecified |
| /Skills/Engine/unreal-trim/measure | Markdown · Extras/AgentTools/Skills/unreal-trim/measure/SKILL.md | unreal trim measure | unspecified |
| /Skills/Engine/unreal-trim/shaders | Markdown · Extras/AgentTools/Skills/unreal-trim/shaders/SKILL.md | unreal trim shaders | unspecified |
| /Skills/Engine/unreal-trim/validate | Markdown · Extras/AgentTools/Skills/unreal-trim/validate/SKILL.md | unreal trim validate | unspecified |
| /Skills/PCG | Markdown · Plugins/PCG/Skills/SKILL.md | PCG | unspecified |
| /Skills/PCG/debug-inspection | Markdown · Plugins/PCG/Skills/debug-inspection/SKILL.md | debug inspection | unspecified |
| /Skills/PCG/manual-edit | Markdown · Plugins/PCG/Skills/manual-edit/SKILL.md | manual edit | unspecified |
| /Skills/PCG/performance | Markdown · Plugins/PCG/Skills/performance/SKILL.md | performance | unspecified |
| /Skills/PCG/runtime-generation-setup | Markdown · Plugins/PCG/Skills/runtime-generation-setup/SKILL.md | runtime generation setup | unspecified |
| /Skills/PCG/runtime-generation-setup/landscape | Markdown · Plugins/PCG/Skills/runtime-generation-setup/landscape/SKILL.md | runtime generation setup landscape | unspecified |
| /Skills/PCG/runtime-generation-setup/meshterrain | Markdown · Plugins/PCG/Skills/runtime-generation-setup/meshterrain/SKILL.md | runtime generation setup meshterrain | unspecified |
| /Skills/PCG/runtime-generation-validation | Markdown · Plugins/PCG/Skills/runtime-generation-validation/SKILL.md | runtime generation validation | unspecified |
| /Skills/PCG/runtime-generation-validation/landscape | Markdown · Plugins/PCG/Skills/runtime-generation-validation/landscape/SKILL.md | runtime generation validation landscape | unspecified |
| /Skills/PCG/runtime-generation-validation/meshterrain | Markdown · Plugins/PCG/Skills/runtime-generation-validation/meshterrain/SKILL.md | runtime generation validation meshterrain | unspecified |
| /Skills/PCG/runtime-generation/low-end-devices | Markdown · Plugins/PCG/Skills/runtime-generation/low-end-devices/SKILL.md | runtime generation low end devices | unspecified |
| /SlateInspectorToolset/Python/slate_inspector_toolset/skills/input_simulation_PY.SlateInspectorInputSimulationSkill | Python · Plugins/Experimental/Toolsets/SlateInspectorToolset/Content/Python/slate_inspector_toolset/skills/input_simulation.py | Slate Inspector Input Simulation | unspecified |
| /TextureGraphToolset/Python/texturegraph_skills/texturegraph_authoring_PY.TextureGraphAuthoringSkill | Python · Plugins/Experimental/Toolsets/TextureGraphToolset/Content/Python/texturegraph_skills/texturegraph_authoring.py | Texture Graph Authoring | unspecified |
| /WidgetStaticAnalysisToolset/Python/widget_static_analysis_toolset/skills/generate_widget_description_document_PY.GenerateWidgetDescriptionDocumentSkill | Python · Plugins/Experimental/Toolsets/WidgetStaticAnalysisToolset/Content/Python/widget_static_analysis_toolset/skills/generate_widget_description_document.py | Generate Widget Description Document | unspecified |

## Source-only definitions

The static pass looks for skill Markdown, Python skill decorators or bases, and native class declarations. A base class or test may have no public key. No absence implies disabled status.

| Source | Name |
| --- | --- |
| Plugins/Animation/MLDeformer/MLDeformerFramework/Content/Python/ml_deformer_toolset/skills/ml_deformer.py | MLDeformerSkill |
| Plugins/Experimental/Animation/AnimGenOffline/Content/Python/animgenoffline_toolset/skills/animgenoffline.py | AnimGenOfflineSkill |
| Plugins/Experimental/Animation/Kimodo/Content/Python/kimodo_toolset/skills/kimodo.py | KimodoSkill |
| Plugins/Experimental/Toolsets/SequencerAnimMixerToolset/Content/Python/sequencer_animmixer_toolset/skills/animmixer.py | SequencerAnimMixerSkill |
| Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCGMarkdownSkill |
| Plugins/Experimental/Toolsets/PCGToolset/Source/PCGToolset/Public/PCGToolsetSkills.h | PCGGraphGenerationSkill |
| Plugins/Experimental/ToolsetRegistry/Source/ToolsetRegistryEditor/Private/Tests/AgentSkillsTest.h | AgentSkillCustomPrompt |
| Plugins/Experimental/ToolsetRegistry/Source/ToolsetRegistryEditor/Private/Tests/AgentSkillsTest.h | AgentSkillTransient |

[Provenance and instruction fingerprints](AGENT_SKILLS.json)
