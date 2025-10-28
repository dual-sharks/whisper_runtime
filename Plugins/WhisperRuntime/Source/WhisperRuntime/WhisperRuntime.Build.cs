// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class WhisperRuntime : ModuleRules
{
	public WhisperRuntime(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		// Core dependencies
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"Projects"
			}
		);
		
		// Audio dependencies for microphone capture
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"AudioCapture",
				"AudioCaptureCore",
				"AudioMixer",
				"SignalProcessing"
			}
		);
		
		// whisper.cpp ThirdParty setup
		string ThirdPartyPath = Path.Combine(ModuleDirectory, "..", "ThirdParty", "whispercpp");
		string IncludePath = Path.Combine(ThirdPartyPath, "include");
		
		// Add include paths
		PublicIncludePaths.Add(IncludePath);
		
		// Link against pre-built static libraries
		if (Target.Platform == UnrealTargetPlatform.Mac)
		{
			string LibPath = Path.Combine(ThirdPartyPath, "lib", "Mac");
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libwhisper.a"));
			// ggml is split into multiple static libs
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libggml.a"));
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libggml-base.a"));
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libggml-cpu.a"));
			// Accelerate framework is used by ggml on macOS
			PublicFrameworks.Add("Accelerate");
		}
		else if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			string LibPath = Path.Combine(ThirdPartyPath, "lib", "Win64");
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "whisper.lib"));
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "ggml.lib"));
		}
		else if (Target.Platform == UnrealTargetPlatform.Linux)
		{
			string LibPath = Path.Combine(ThirdPartyPath, "lib", "Linux");
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libwhisper.a"));
			PublicAdditionalLibraries.Add(Path.Combine(LibPath, "libggml.a"));
		}
		
		// Disable unused GGML backends (CPU-only build)
		PublicDefinitions.AddRange(new string[]
		{
			"GGML_USE_CPU=1",
			"GGML_USE_CUDA=0",
			"GGML_USE_METAL=0",
			"GGML_USE_OPENCL=0",
			"GGML_USE_VULKAN=0",
			"GGML_USE_SYCL=0",
			"GGML_USE_BLAS=0",
			// Note: do not force GGML_USE_ACCELERATE here; let the prebuilt libs decide
			"WHISPER_USE_COREML=0",
			"WHISPER_USE_OPENVINO=0",
			"GGML_VERSION=\"1.0.0\"",
			"GGML_COMMIT=\"ue5-integration\""
		});
		
		// OpenMP selection
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicDefinitions.Add("GGML_USE_OPENMP=1");
		}
		else if (Target.Platform == UnrealTargetPlatform.Linux)
		{
			PublicDefinitions.Add("GGML_USE_OPENMP=1");
		}
		else if (Target.Platform == UnrealTargetPlatform.Mac)
		{
			PublicDefinitions.Add("GGML_USE_OPENMP=0");
		}
		
		// Platform-specific configuration
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicDefinitions.Add("_CRT_SECURE_NO_WARNINGS");
		}
		
		// Third-party code settings (match UE defaults: no RTTI/exceptions)
		bEnableExceptions = false;
		bUseRTTI = false;
		
		// Optimization settings for whisper.cpp
		if (Target.Configuration == UnrealTargetConfiguration.Shipping ||
		    Target.Configuration == UnrealTargetConfiguration.Development)
		{
			OptimizeCode = CodeOptimization.InShippingBuildsOnly;
		}
	}
}
