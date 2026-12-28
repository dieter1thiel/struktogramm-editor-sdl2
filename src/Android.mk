LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := main

LOCAL_C_INCLUDES := $(SDL_PATH)/include $(SDL_TTF_PATH)

LOCAL_SRC_FILES := main.c struktogramm.c katce_graphics.c katce_text.c touch_buttons.c

LOCAL_SHARED_LIBRARIES := SDL2 SDL2_ttf

LOCAL_LDLIBS := -lGLESv1_CM -lGLESv2 -llog

include $(BUILD_SHARED_LIBRARY)



