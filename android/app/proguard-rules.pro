# Keep JNI entry points
-keepclasseswithmembernames class * {
    native <methods>;
}
-keep class com.retrops2.NativeBridge { *; }
-keep class com.retrops2.BiosValidationResult { *; }
-keep class com.retrops2.BiosInfo { *; }
-keep class com.retrops2.LoadResult { *; }
-keep class com.retrops2.IsoInfo { *; }
