#include "host/android_bridge.h"

#ifdef __ANDROID__
#include <SDL3/SDL.h>
#include <android/log.h>
#include <jni.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/host.h"
#ifdef AC_HAVE_INSTALLER
#include "host/installer.h"
#endif
#include "host/touch_controls.h"

static char g_android_root[1024];
static int g_android_root_ready;

static void android_call_void_method(const char *name, const char *sig, int has_arg, jint int_arg, jboolean bool_arg, int is_bool) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject act = (jobject)SDL_GetAndroidActivity();
    jclass cls;
    jmethodID mid;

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
    mid = (*env)->GetMethodID(env, cls, name, sig);
    if (mid) {
        if (!has_arg) {
            (*env)->CallVoidMethod(env, act, mid);
        } else if (is_bool) {
            (*env)->CallVoidMethod(env, act, mid, bool_arg);
        } else {
            (*env)->CallVoidMethod(env, act, mid, int_arg);
        }
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
    }
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
}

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
    if (duration_ms <= 0) {
        return;
    }
    android_call_void_method("hapticTick", "(I)V", 1, (jint)duration_ms, JNI_FALSE, 0);
}

void Host_AndroidTouchSetMode(int mode) {
    android_call_void_method("setTouchMode", "(I)V", 1, (jint)mode, JNI_FALSE, 0);
}

void Host_AndroidTouchSetHaptics(int enabled) {
    android_call_void_method("setTouchHaptics", "(Z)V", 1, 0, enabled ? JNI_TRUE : JNI_FALSE, 1);
}

void Host_AndroidTouchResetInput(void) {
    android_call_void_method("resetTouchInput", "()V", 0, 0, JNI_FALSE, 0);
}

void Host_AndroidTouchResetLayout(void) {
    android_call_void_method("resetTouchLayout", "()V", 0, 0, JNI_FALSE, 0);
}

void Host_AndroidTouchOpenEditor(void) {
    android_call_void_method("openTouchEditor", "()V", 0, 0, JNI_FALSE, 0);
}

void Host_AndroidOpenLocaleInstaller(const char *base_disc_path, const char *locale_root_dir) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject act = (jobject)SDL_GetAndroidActivity();
    jclass cls;
    jmethodID mid;
    jstring j_base;
    jstring j_root;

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
    mid = (*env)->GetMethodID(env, cls, "openLocaleInstaller", "(Ljava/lang/String;Ljava/lang/String;)V");
    if (mid) {
        j_base = (*env)->NewStringUTF(env, base_disc_path ? base_disc_path : "");
        j_root = (*env)->NewStringUTF(env, locale_root_dir ? locale_root_dir : "");
        (*env)->CallVoidMethod(env, act, mid, j_base, j_root);
        if (j_base) (*env)->DeleteLocalRef(env, j_base);
        if (j_root) (*env)->DeleteLocalRef(env, j_root);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
    }
    (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, act);
}

#ifdef AC_HAVE_INSTALLER
typedef struct {
    JNIEnv *env;
    jobject thiz;
    jmethodID mid;
    int last_pct;
} LocaleProgressCtx;

static void locale_progress_trampoline(float fraction, const char *message, void *user_data) {
    LocaleProgressCtx *ctx = (LocaleProgressCtx *)user_data;
    int pct;
    jstring jmsg;
    if (!ctx || !ctx->env || !ctx->thiz || !ctx->mid || !message) {
        return;
    }
    pct = (int)(fraction * 100.0f);
    if (pct == ctx->last_pct && fraction < 1.0f && fraction > 0.0f) {
        return;
    }
    ctx->last_pct = pct;
    jmsg = (*ctx->env)->NewStringUTF(ctx->env, message);
    if (jmsg) {
        (*ctx->env)->CallVoidMethod(ctx->env, ctx->thiz, ctx->mid, (jfloat)fraction, jmsg);
        if ((*ctx->env)->ExceptionCheck(ctx->env)) {
            (*ctx->env)->ExceptionClear(ctx->env);
        }
        (*ctx->env)->DeleteLocalRef(ctx->env, jmsg);
    }
}
#endif

JNIEXPORT jstring JNICALL
Java_io_github_aftonstjarna_ac1_AcActivity_nativeInstallLocale(
    JNIEnv *env,
    jobject thiz,
    jstring j_file_path,
    jboolean j_is_patch,
    jstring j_base_disc,
    jstring j_locale_root
) {
#ifdef AC_HAVE_INSTALLER
    const char *file_path = j_file_path ? (*env)->GetStringUTFChars(env, j_file_path, NULL) : NULL;
    const char *base_disc = j_base_disc ? (*env)->GetStringUTFChars(env, j_base_disc, NULL) : NULL;
    const char *locale_root = j_locale_root ? (*env)->GetStringUTFChars(env, j_locale_root, NULL) : NULL;
    char code_buf[32];
    char msg_buf[1024];
    char out_buf[1200];
    int rc;
    LocaleProgressCtx pctx;
    jclass cls;

    code_buf[0] = '\0';
    msg_buf[0] = '\0';
    pctx.env = env;
    pctx.thiz = thiz;
    pctx.mid = NULL;
    pctx.last_pct = -1;
    cls = (*env)->GetObjectClass(env, thiz);
    if (cls) {
        pctx.mid = (*env)->GetMethodID(env, cls, "onLocaleInstallProgress", "(FLjava/lang/String;)V");
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            pctx.mid = NULL;
        }
        (*env)->DeleteLocalRef(env, cls);
    }

    if (j_is_patch) {
        if (!base_disc || !base_disc[0]) {
            rc = 1;
            snprintf(msg_buf, sizeof(msg_buf), "Base USA disc image is required to apply an .xdelta patch.");
        } else {
            rc = ac_installer_install_locale_ex(
                base_disc, file_path, NULL, locale_root,
                locale_progress_trampoline, &pctx,
                code_buf, sizeof(code_buf), msg_buf, sizeof(msg_buf));
        }
    } else {
        rc = ac_installer_install_locale_ex(
            file_path, NULL, (base_disc && base_disc[0]) ? base_disc : NULL, locale_root,
            locale_progress_trampoline, &pctx,
            code_buf, sizeof(code_buf), msg_buf, sizeof(msg_buf));
    }

    if (file_path) (*env)->ReleaseStringUTFChars(env, j_file_path, file_path);
    if (base_disc) (*env)->ReleaseStringUTFChars(env, j_base_disc, base_disc);
    if (locale_root) (*env)->ReleaseStringUTFChars(env, j_locale_root, locale_root);

    if (rc == 0) {
        char toast_desc[64];
        snprintf(toast_desc, sizeof(toast_desc), "Installed %s pack", code_buf[0] ? code_buf : "locale");
        Host_RequestLocaleRescan("Locale Installed", toast_desc);
        snprintf(out_buf, sizeof(out_buf), "OK|%s|%s", code_buf[0] ? code_buf : "jp", msg_buf);
    } else {
        snprintf(out_buf, sizeof(out_buf), "ERR|%s", msg_buf[0] ? msg_buf : "Locale pack install failed.");
    }
    return (*env)->NewStringUTF(env, out_buf);
#else
    (void)thiz;
    (void)j_file_path;
    (void)j_is_patch;
    (void)j_base_disc;
    (void)j_locale_root;
    return (*env)->NewStringUTF(env, "ERR|Embedded installer is disabled in this build.");
#endif
}

JNIEXPORT void JNICALL
Java_io_github_aftonstjarna_ac1_AcActivity_nativeTouchAction(JNIEnv *env, jobject thiz, jstring action_id, jboolean pressed) {
    const char *utf;
    (void)thiz;
    if (!action_id) {
        return;
    }
    utf = (*env)->GetStringUTFChars(env, action_id, NULL);
    if (utf) {
        Host_TouchOnAction(utf, pressed ? 1 : 0);
        (*env)->ReleaseStringUTFChars(env, action_id, utf);
    }
}

JNIEXPORT void JNICALL
Java_io_github_aftonstjarna_ac1_AcActivity_nativeTouchMove(JNIEnv *env, jobject thiz, jfloat x, jfloat y) {
    (void)env;
    (void)thiz;
    Host_TouchOnMove((float)x, (float)y);
}

JNIEXPORT void JNICALL
Java_io_github_aftonstjarna_ac1_AcActivity_nativeTouchStick(JNIEnv *env, jobject thiz, jstring action_id, jfloat x, jfloat y) {
    const char *utf;
    (void)thiz;
    if (!action_id) {
        return;
    }
    utf = (*env)->GetStringUTFChars(env, action_id, NULL);
    if (utf) {
        Host_TouchOnStick(utf, (float)x, (float)y);
        (*env)->ReleaseStringUTFChars(env, action_id, utf);
    }
}

JNIEXPORT void JNICALL
Java_io_github_aftonstjarna_ac1_AcActivity_nativeTouchLook(JNIEnv *env, jobject thiz, jfloat dx, jfloat dy) {
    (void)env;
    (void)thiz;
    Host_TouchOnLook((float)dx, (float)dy);
}

JNIEXPORT void JNICALL
Java_io_github_aftonstjarna_ac1_AcActivity_nativeTouchEditorChanged(JNIEnv *env, jobject thiz, jboolean editing) {
    (void)env;
    (void)thiz;
    Host_TouchOnEditorChanged(editing ? 1 : 0);
}

JNIEXPORT void JNICALL
Java_io_github_aftonstjarna_ac1_AcActivity_nativeTouchReset(JNIEnv *env, jobject thiz) {
    (void)env;
    (void)thiz;
    Host_TouchClearLocal();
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

void Host_AndroidTouchSetMode(int mode) {
    (void)mode;
}

void Host_AndroidTouchSetHaptics(int enabled) {
    (void)enabled;
}

void Host_AndroidTouchResetInput(void) {
}

void Host_AndroidTouchResetLayout(void) {
}

void Host_AndroidTouchOpenEditor(void) {
}

void Host_AndroidOpenLocaleInstaller(const char *base_disc_path, const char *locale_root_dir) {
    (void)base_disc_path;
    (void)locale_root_dir;
}

#endif /* __ANDROID__ */
