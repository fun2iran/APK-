// main.c
// barname baraye Redmi A2+ - wake screen ba accelerometer
#include <android_native_app_glue.h>
#include <android/sensor.h>
#include <android/log.h>
#include <jni.h>

#define TAG "WakeUpC"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

static ASensorManager* g_sm = NULL;
static ASensorEventQueue* g_eq = NULL;
static ASensor* g_acc = NULL;
static int g_state = 0;

static void wake_screen(struct android_app* app) {
    JNIEnv* env;
    (*app->activity->vm)->AttachCurrentThread(app->activity->vm, &env, NULL);

    jclass cc = (*env)->GetObjectClass(env, app->activity->clazz);
    jmethodID gs = (*env)->GetMethodID(env, cc, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    jobject pm = (*env)->CallObjectMethod(env, app->activity->clazz, gs, (*env)->NewStringUTF(env, "power"));

    jclass pmc = (*env)->GetObjectClass(env, pm);
    jmethodID nwl = (*env)->GetMethodID(env, pmc, "newWakeLock", "(ILjava/lang/String;)Landroid/os/PowerManager$WakeLock;");
    // 0x1000000A = SCREEN_BRIGHT_WAKE_LOCK | ACQUIRE_CAUSES_WAKEUP
    jobject wl = (*env)->CallObjectMethod(env, pm, nwl, 0x1000000A, (*env)->NewStringUTF(env, "WakeUpC"));

    jclass wlc = (*env)->GetObjectClass(env, wl);
    (*env)->CallVoidMethod(env, wl, (*env)->GetMethodID(env, wlc, "acquire", "()V"));
    (*env)->CallVoidMethod(env, wl, (*env)->GetMethodID(env, wlc, "release", "()V"));

    (*app->activity->vm)->DetachCurrentThread(app->activity->vm);
    LOGI("WOKE");
}

static int32_t sensor_cb(struct android_app* app, ASensorEvent* ev) {
    if (ev->type == ASENSOR_TYPE_ACCELEROMETER) {
        float z = ev->acceleration.z;
        // vaghti az ofoghi (z~0) be amoodi (z>7) mire
        if (g_state == 0 && z > 7.0f) { g_state = 1; wake_screen(app); }
        else if (g_state == 1 && z < 2.0f) { g_state = 0; }
    }
    return 0;
}

static void cmd_cb(struct android_app* app, int32_t cmd) {
    if (cmd == APP_CMD_INIT_WINDOW) LOGI("win");
}

void android_main(struct android_app* app) {
    app->onAppCmd = cmd_cb;

    // getInstanceForPackage const bar mi gardanad; baraye raf-e warning cast mikonim
    g_sm = (ASensorManager*)ASensorManager_getInstanceForPackage(NULL);
    if (!g_sm) { LOGI("no sensor manager"); return; }

    g_acc = ASensorManager_getDefaultSensor(g_sm, ASENSOR_TYPE_ACCELEROMETER);
    if (!g_acc) { LOGI("no acc"); return; }

    g_eq = ASensorManager_createEventQueue(g_sm, app->looper, LOOPER_ID_USER, NULL, NULL);
    if (!g_eq) { LOGI("no event queue"); return; }

    // in tabe 4 arguman mikhahad: queue, sensor, samplingPeriodUs, maxBatchReportLatencyUs
    ASensorEventQueue_registerSensor(g_eq, g_acc, 200000, 0);

    while (1) {
        int ev; struct android_poll_source* s;
        while (ALooper_pollAll(-1, NULL, &ev, (void**)&s) >= 0) {
            if (s) s->process(app, s);

            if (app->destroyRequested) {
                ASensorEventQueue_disableSensor(g_eq, g_acc);
                ASensorManager_destroyEventQueue(g_sm, g_eq);
                return;
            }

            ASensorEvent e;
            while (ASensorEventQueue_getEvents(g_eq, &e, 1) > 0) {
                sensor_cb(app, &e);
            }
        }
    }
}
