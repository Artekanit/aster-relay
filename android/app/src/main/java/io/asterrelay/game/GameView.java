package io.asterrelay.game;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Insets;
import android.graphics.Paint;
import android.graphics.RectF;
import android.os.Build;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;

final class GameView extends View {
    static {
        System.loadLibrary("aster_android");
    }

    // Shared input IDs from logic/relay.asm.
    private static final int UP = 1, LEFT = 2, DOWN = 3, RIGHT = 4, ACCEPT = 5, RESET = 6;
    private static final int BACKGROUND = 0xff050911;
    private final int width;
    private final int height;
    private final int[] pixels;
    private final Bitmap frame;
    private final Paint paint = new Paint();
    private final RectF viewport = new RectF();

    GameView(Context context) {
        super(context);
        if (!nativeInit()) {
            throw new IllegalStateException("Could not load the relay rules.");
        }
        width = nativeWidth();
        height = nativeHeight();
        pixels = new int[width * height];
        frame = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
        paint.setFilterBitmap(false);
        setContentDescription(context.getString(R.string.game_controls));
        setFocusableInTouchMode(true);
        requestFocus();

        setOnApplyWindowInsetsListener((view, insets) -> {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                Insets safe = insets.getInsets(
                    WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                view.setPadding(safe.left, safe.top, safe.right, safe.bottom);
            }
            return insets;
        });
        updateFrame();
    }

    private void updateFrame() {
        nativeFrame(pixels);
        frame.setPixels(pixels, 0, width, 0, 0, width, height);
        invalidate();
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        canvas.drawColor(BACKGROUND);
        int safeWidth = getWidth() - getPaddingLeft() - getPaddingRight();
        int safeHeight = getHeight() - getPaddingTop() - getPaddingBottom();
        float scale = Math.min(safeWidth / (float) width, safeHeight / (float) height);
        if (scale <= 0) {
            viewport.setEmpty();
            return;
        }
        float left = getPaddingLeft() + (safeWidth - width * scale) / 2;
        float top = getPaddingTop() + (safeHeight - height * scale) / 2;
        viewport.set(left, top, left + width * scale, top + height * scale);
        canvas.drawBitmap(frame, null, viewport, paint);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                return viewport.contains(event.getX(), event.getY());
            case MotionEvent.ACTION_UP:
                if (viewport.contains(event.getX(), event.getY())) {
                    int x = (int) ((event.getX() - viewport.left) * width / viewport.width());
                    int y = (int) ((event.getY() - viewport.top) * height / viewport.height());
                    if (nativePress(x, y)) {
                        updateFrame();
                        super.performClick();
                    }
                }
                return true;
            default:
                return true;
        }
    }

    @Override
    public boolean performClick() {
        super.performClick();
        if (nativeAction(ACCEPT)) {
            updateFrame();
        }
        return true;
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        int action = keyAction(keyCode);
        if (action == 0) {
            return super.onKeyDown(keyCode, event);
        }
        if (event.getRepeatCount() == 0 && nativeAction(action)) {
            updateFrame();
        }
        return true;
    }

    private static int keyAction(int key) {
        switch (key) {
            case KeyEvent.KEYCODE_DPAD_UP: case KeyEvent.KEYCODE_W: return UP;
            case KeyEvent.KEYCODE_DPAD_LEFT: case KeyEvent.KEYCODE_A: return LEFT;
            case KeyEvent.KEYCODE_DPAD_DOWN: case KeyEvent.KEYCODE_S: return DOWN;
            case KeyEvent.KEYCODE_DPAD_RIGHT: case KeyEvent.KEYCODE_D: return RIGHT;
            case KeyEvent.KEYCODE_ENTER: case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_SPACE: return ACCEPT;
            case KeyEvent.KEYCODE_R: return RESET;
            default: return 0;
        }
    }

    private static native boolean nativeInit();
    private static native int nativeWidth();
    private static native int nativeHeight();
    private static native boolean nativeAction(int action);
    private static native boolean nativePress(int x, int y);
    private static native void nativeFrame(int[] target);
}
