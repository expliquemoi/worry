#include <jni.h>
#include <pthread.h>
#include <stdio.h>

#include <android/keycodes.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>

#include "android_app.h"
#include "platform.h"
#include "video_android.h"

/* JNI bridge between MainActivity (Java) and the shared app: the app's main
 * loop runs on its own thread (the shared main.c, compiled as projetdev_main),
 * touches and keys come from Java, the SurfaceView's window receives the UI
 * framebuffer and Java's dialog provides the system keyboard. */

extern int projetdev_main(int argc, char **argv);

static JavaVM *g_vm;
static jobject g_activity;
static jmethodID g_mid_keyboard;
static pthread_t g_app_thread;
static volatile bool g_started;

static void *app_thread(void *arg)
{
    (void)arg;
    char name[] = "projetdev";
    char *argv[] = { name, NULL };
    projetdev_main(1, argv);
    android_system_activity(false);
    return NULL;
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeCreate(JNIEnv *env, jobject thiz)
{
    if (g_started) return;
    if ((*env)->GetJavaVM(env, &g_vm) != 0) return;
    g_activity = (*env)->NewGlobalRef(env, thiz);
    if (!g_activity) return;
    jclass cls = (*env)->FindClass(env, "dev/projetdev/app/MainActivity");
    if (cls) {
        g_mid_keyboard = (*env)->GetMethodID(env, cls, "keyboardDialog",
                                             "(Ljava/lang/String;Ljava/lang/String;IZZ)Ljava/lang/String;");
        (*env)->DeleteLocalRef(env, cls);
    }
    if (!g_mid_keyboard && (*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    g_started = true;
    android_system_activity(true);
    if (pthread_create(&g_app_thread, NULL, app_thread, NULL) != 0) {
        g_started = false;
        android_system_activity(false);
    }
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeDestroy(JNIEnv *env, jobject thiz)
{
    (void)env;
    (void)thiz;
    android_system_activity(false);
    android_input_reset();
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeSurface(JNIEnv *env, jobject thiz, jobject surface)
{
    (void)thiz;
    if (!surface) {
        video_android_attach_window(NULL);
        return;
    }
    ANativeWindow *window = ANativeWindow_fromSurface(env, surface);
    video_android_attach_window(window);
    if (window) ANativeWindow_release(window);
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeSurfaceDestroyed(JNIEnv *env, jobject thiz)
{
    (void)env;
    (void)thiz;
    video_android_attach_window(NULL);
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeSurfaceOverlay(JNIEnv *env, jobject thiz, jobject surface)
{
    (void)thiz;
    if (!surface) {
        android_present_attach(NULL);
        return;
    }
    ANativeWindow *window = ANativeWindow_fromSurface(env, surface);
    android_present_attach(window);
    if (window) ANativeWindow_release(window);
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeSurfaceOverlayDestroyed(JNIEnv *env, jobject thiz)
{
    (void)env;
    (void)thiz;
    android_present_attach(NULL);
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeTouch(JNIEnv *env, jobject thiz, jint id, jfloat x, jfloat y,
                                                jint action)
{
    (void)env;
    (void)thiz;
    android_input_touch(action, id, x, y);
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeKey(JNIEnv *env, jobject thiz, jint keycode, jboolean down)
{
    (void)env;
    (void)thiz;
    android_input_key(keycode, down == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_dev_projetdev_app_MainActivity_nativeStick(JNIEnv *env, jobject thiz, jfloat lx, jfloat ly,
                                                jfloat rx, jfloat ry)
{
    (void)env;
    (void)thiz;
    android_input_stick(lx, ly, rx, ry);
}

bool android_call_show_keyboard(const char *hint, const char *initial, unsigned max_length,
                                bool numbers, bool predictive, char *out, size_t out_size)
{
    if (!g_vm || !g_activity || !g_mid_keyboard || !out || !out_size) return false;
    JNIEnv *env = NULL;
    bool attached = false;
    if ((*g_vm)->GetEnv(g_vm, (void **)&env, JNI_VERSION_1_6) != JNI_OK) {
        if ((*g_vm)->AttachCurrentThread(g_vm, &env, NULL) != JNI_OK) return false;
        attached = true;
    }
    jstring jhint = (*env)->NewStringUTF(env, hint ? hint : "");
    jstring jinitial = (*env)->NewStringUTF(env, initial ? initial : "");
    bool ok = false;
    if (jhint && jinitial) {
        jstring result = (jstring)(*env)->CallObjectMethod(env, g_activity, g_mid_keyboard, jhint, jinitial,
                                                           (jint)max_length, numbers ? JNI_TRUE : JNI_FALSE,
                                                           predictive ? JNI_TRUE : JNI_FALSE);
        if (result) {
            const char *utf = (*env)->GetStringUTFChars(env, result, NULL);
            if (utf) {
                snprintf(out, out_size, "%s", utf);
                ok = true;
                (*env)->ReleaseStringUTFChars(env, result, utf);
            }
            (*env)->DeleteLocalRef(env, result);
        }
    }
    if (jhint) (*env)->DeleteLocalRef(env, jhint);
    if (jinitial) (*env)->DeleteLocalRef(env, jinitial);
    if (attached) (*g_vm)->DetachCurrentThread(g_vm);
    return ok;
}
