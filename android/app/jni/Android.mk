JNI_PATH := $(call my-dir)
SDL_PATH := $(JNI_PATH)/SDL
SDL_TTF_PATH := $(JNI_PATH)/SDL_ttf

include $(SDL_PATH)/Android.mk
include $(SDL_TTF_PATH)/Android.mk
include $(JNI_PATH)/../../../src/Android.mk
