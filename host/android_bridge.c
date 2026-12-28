#include "host/android_bridge.h"

#ifdef __ANDROID__
#include <SDL3/SDL.h>
#include <android/log.h>
#include <jni.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char g_android_root[1024];
static int g_android_root_ready;

const char *Host_AndroidStorageRoot(void) {
    if (!g_android_root_ready) {
        const char *root = NULL;
        if ((SDL_GetAndroidExternalStorageState() & SDL_ANDROID_EXTERNAL_STORAGE_WRITE) != 0) {
            root = SDL_GetAndroidExternalStoragePath();
        }
        if (!root || !root[0]) {
            root = SDL_GetAndroidInternalStoragePath();
        }
        if (!root || !root[0]) {
            root = ".";
        }
        size_t len = strlen(root);
        if (len > 0 && root[len - 1] == '/') {
            snprintf(g_android_root, sizeof(g_android_root), "%s", root);
        } else {
            snprintf(g_android_root, sizeof(g_android_root), "%s/", root);
        }
        SDL_CreateDirectory(g_android_root);
        g_android_root_ready = 1;
    }
    return g_android_root;
}

int Host_AndroidPickDisc(const char *default_out_dir, char *out_path, size_t out_path_len, int *out_preset) {
    JNIEnv *env;
    jobject act;
    jclass cls;
    jmethodID mid;
    jstring j_default_out;
    jstring j_result;
    const char *utf;
    const char *sep;
    int preset = 1;
    int rc = -1;

    if (out_path && out_path_len > 0) {
        out_path[0] = '\0';
    }
    if (out_preset) {
        *out_preset = 1;
    }

    env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    act = (jobject)SDL_GetAndroidActivity();
    if (!env || !act) {
        __android_log_write(ANDROID_LOG_ERROR, "AC1", "Host_AndroidPickDisc: missing JNIEnv or Activity");
        return -1;
    }

    cls = (*env)->GetObjectClass(env, act);
    if (!cls) {
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
        }
        (*env)->DeleteLocalRef(env, act);
        return -1;
    }

    mid = (*env)->GetMethodID(env, cls, "pickDiscBlocking", "(Ljava/lang/String;)Ljava/lang/String;");
    if (!mid) {
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
        }
        __android_log_write(ANDROID_LOG_ERROR, "AC1", "Host_AndroidPickDisc: pickDiscBlocking not found");
        (*env)->DeleteLocalRef(env, cls);
        (*env)->DeleteLocalRef(env, act);
        return -1;
    }

    j_default_out = (*env)->NewStringUTF(env, default_out_dir ? default_out_dir : "");
    j_result = (jstring)(*env)->CallObjectMethod(env, act, mid, j_default_out);
    if (j_default_out) {
        (*env)->DeleteLocalRef(env, j_default_out);
    }

    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
        __android_log_write(ANDROID_LOG_ERROR, "AC1", "Host_AndroidPickDisc: Java exception in pickDiscBlocking");
        if (j_result) {
            (*env)->DeleteLocalRef(env, j_result);
        }
        (*env)->DeleteLocalRef(env, cls);
        (*env)->DeleteLocalRef(env, act);
        return -1;
    }

    if (!j_result) {
        rc = 0;
    } else {
        utf = (*env)->GetStringUTFChars(env, j_result, NULL);
        if (!utf || !utf[0]) {
            rc = 0;
        } else {
            sep = strchr(utf, '|');
            if (sep) {
                preset = atoi(utf);
                if (preset != 2) {
                    preset = 1;
                }
                sep++;
            } else {
                sep = utf;
            }
            if (out_preset) {
                *out_preset = preset;
            }
            if (sep[0] && out_path && out_path_len > 0) {
                snprintf(out_path, out_path_len, "%s", sep);
                rc = 1;
            } else {
                rc = 0;
            }
        }
        if (utf) {
            (*env)->ReleaseStringUTFChars(env, j_result, utf);
        }
        (*env)->DeleteLocalRef(env, j_result);
    }

    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
    return rc;
}

void Host_AndroidHapticTick(int duration_ms) {
    JNIEnv *env;
    jobject act;
    jclass cls;
    jmethodID mid;

    if (duration_ms <= 0) {
        return;
    }
    env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    act = (jobject)SDL_GetAndroidActivity();
    if (!env || !act) {
        return;
    }
    cls = (*env)->GetObjectClass(env, act);
    if (!cls) {
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
        }
        (*env)->DeleteLocalRef(env, act);
        return;
    }
    mid = (*env)->GetMethodID(env, cls, "hapticTick", "(I)V");
    if (mid) {
        (*env)->CallVoidMethod(env, act, mid, (jint)duration_ms);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
    }
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
}

#else

const char *Host_AndroidStorageRoot(void) {
    return "";
}

int Host_AndroidPickDisc(const char *default_out_dir, char *out_path, size_t out_path_len, int *out_preset) {
    (void)default_out_dir;
    (void)out_preset;
    if (out_path && out_path_len > 0) {
        out_path[0] = '\0';
    }
    return -1;
}

void Host_AndroidHapticTick(int duration_ms) {
    (void)duration_ms;
}

#endif /* __ANDROID__ */
