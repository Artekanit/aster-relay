#include <jni.h>

#include "ui.h"

static AsterGame game;
static uint32_t pixels[ASTER_PIXELS];

JNIEXPORT jboolean JNICALL
Java_io_asterrelay_game_GameView_nativeInit(JNIEnv *env, jclass type)
{
    (void)env;
    (void)type;
    return aster_init(&game);
}

JNIEXPORT jint JNICALL
Java_io_asterrelay_game_GameView_nativeWidth(JNIEnv *env, jclass type)
{
    (void)env;
    (void)type;
    return ASTER_WIDTH;
}

JNIEXPORT jint JNICALL
Java_io_asterrelay_game_GameView_nativeHeight(JNIEnv *env, jclass type)
{
    (void)env;
    (void)type;
    return ASTER_HEIGHT;
}

JNIEXPORT jboolean JNICALL
Java_io_asterrelay_game_GameView_nativeAction(JNIEnv *env, jclass type, jint action)
{
    (void)env;
    (void)type;
    return aster_action(&game, action);
}

JNIEXPORT jboolean JNICALL
Java_io_asterrelay_game_GameView_nativePress(JNIEnv *env, jclass type, jint x, jint y)
{
    (void)env;
    (void)type;
    return aster_press(&game, x, y);
}

JNIEXPORT void JNICALL
Java_io_asterrelay_game_GameView_nativeFrame(JNIEnv *env, jclass type, jintArray target)
{
    (void)type;
    aster_draw(&game, pixels);
    (*env)->SetIntArrayRegion(env, target, 0, ASTER_PIXELS, (const jint *)pixels);
}
