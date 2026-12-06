# SDL3 Android Native C++ Demo

Dự án mẫu Android Studio tích hợp mã nguồn SDL3 3.4.22. Entry point Java là `MainActivity extends SDLActivity`; mã native ở `app/jni/src/main.cpp`.

## Mở và build
1. Giải nén ZIP và mở thư mục dự án này bằng Android Studio.
2. Cài Android SDK Platform 35 và Android NDK 28.2.13676358 (hoặc chỉnh `ndkVersion` trong `app/build.gradle` theo NDK đã cài).
3. Sync Gradle, chọn thiết bị Android, chạy `app`.

CMake build SDL3 từ `app/jni/SDL` và liên kết với thư viện `main`. ABI được cấu hình arm64-v8a, armeabi-v7a, x86_64.
