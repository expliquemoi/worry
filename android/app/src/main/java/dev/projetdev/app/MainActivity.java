package dev.projetdev.app;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.DialogInterface;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.os.Bundle;
import android.text.InputFilter;
import android.text.InputType;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.widget.EditText;

import java.util.concurrent.CountDownLatch;

/* Projet Dev for Android: the whole app runs in the native library (shared
 * menus, settings and streaming). This Activity gives it a SurfaceView for
 * the 960x544 picture, forwards touches, keys and gamepad axes, and shows
 * the system keyboard dialog the shared code asks for. */
public class MainActivity extends Activity implements SurfaceHolder.Callback {
    static {
        System.loadLibrary("projetdev");
    }

    private native void nativeCreate();
    private native void nativeDestroy();
    private native void nativeSurface(Surface surface);
    private native void nativeSurfaceDestroyed();
    private native void nativeSurfaceOverlay(Surface surface);
    private native void nativeSurfaceOverlayDestroyed();
    private native void nativeTouch(int id, float x, float y, int action);
    private native void nativeKey(int keycode, boolean down);
    private native void nativeStick(float lx, float ly, float rx, float ry);

    private static final float SCREEN_W = 960.0f;
    private static final float SCREEN_H = 544.0f;

    private SurfaceView surfaceView;
    private SurfaceView overlayView;
    private boolean created;
    private boolean dialogOpen;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON
                | WindowManager.LayoutParams.FLAG_FULLSCREEN);
        hideSystemBars();

        surfaceView = new SurfaceView(this);
        surfaceView.getHolder().addCallback(this);
        surfaceView.getHolder().setFormat(PixelFormat.RGBA_8888);
        surfaceView.getHolder().setFixedSize((int) SCREEN_W, (int) SCREEN_H);
        surfaceView.setFocusable(true);
        surfaceView.setFocusableInTouchMode(true);
        surfaceView.setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View v, MotionEvent event) {
                return handleTouch(event);
            }
        });

        overlayView = new SurfaceView(this);
        overlayView.setZOrderOnTop(true);
        overlayView.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override public void surfaceCreated(SurfaceHolder holder) { nativeSurfaceOverlay(holder.getSurface()); }
            @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) { nativeSurfaceOverlay(holder.getSurface()); }
            @Override public void surfaceDestroyed(SurfaceHolder holder) { nativeSurfaceOverlayDestroyed(); }
        });
        overlayView.getHolder().setFormat(PixelFormat.TRANSLUCENT);
        overlayView.getHolder().setFixedSize((int) SCREEN_W, (int) SCREEN_H);

        android.widget.FrameLayout root = new android.widget.FrameLayout(this);
        root.addView(surfaceView);
        root.addView(overlayView);
        setContentView(root);
        nativeCreate();
        created = true;
    }

    private void hideSystemBars() {
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideSystemBars();
    }

    private float mapX(float x) {
        final float w = surfaceView.getWidth();
        return w > 0 ? x * SCREEN_W / w : 0;
    }

    private float mapY(float y) {
        final float h = surfaceView.getHeight();
        return h > 0 ? y * SCREEN_H / h : 0;
    }

    private boolean handleTouch(MotionEvent event) {
        final int action = event.getActionMasked();
        switch (action) {
        case MotionEvent.ACTION_DOWN:
        case MotionEvent.ACTION_POINTER_DOWN:
        case MotionEvent.ACTION_UP:
        case MotionEvent.ACTION_POINTER_UP: {
            final int index = event.getActionIndex();
            final int id = event.getPointerId(index);
            final int code = action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN ? 0 : 2;
            nativeTouch(id, mapX(event.getX(index)), mapY(event.getY(index)), code);
            break;
        }
        case MotionEvent.ACTION_MOVE: {
            for (int i = 0; i < event.getPointerCount(); ++i)
                nativeTouch(event.getPointerId(i), mapX(event.getX(i)), mapY(event.getY(i)), 1);
            break;
        }
        case MotionEvent.ACTION_CANCEL: {
            for (int i = 0; i < event.getPointerCount(); ++i)
                nativeTouch(event.getPointerId(i), 0, 0, 2);
            break;
        }
        default:
            break;
        }
        return true;
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (dialogOpen) return super.dispatchKeyEvent(event);
        final int code = event.getKeyCode();
        final boolean down = event.getAction() == KeyEvent.ACTION_DOWN;
        if (event.getAction() == KeyEvent.ACTION_DOWN || event.getAction() == KeyEvent.ACTION_UP) {
            nativeKey(code, down);
            if (isGameKey(code)) return true;
        }
        return super.dispatchKeyEvent(event);
    }

    private static boolean isGameKey(int code) {
        switch (code) {
        case KeyEvent.KEYCODE_BACK:
        case KeyEvent.KEYCODE_DPAD_UP:
        case KeyEvent.KEYCODE_DPAD_DOWN:
        case KeyEvent.KEYCODE_DPAD_LEFT:
        case KeyEvent.KEYCODE_DPAD_RIGHT:
        case KeyEvent.KEYCODE_DPAD_CENTER:
        case KeyEvent.KEYCODE_ENTER:
        case KeyEvent.KEYCODE_BUTTON_A:
        case KeyEvent.KEYCODE_BUTTON_B:
        case KeyEvent.KEYCODE_BUTTON_X:
        case KeyEvent.KEYCODE_BUTTON_Y:
        case KeyEvent.KEYCODE_BUTTON_L1:
        case KeyEvent.KEYCODE_BUTTON_R1:
        case KeyEvent.KEYCODE_BUTTON_L2:
        case KeyEvent.KEYCODE_BUTTON_R2:
        case KeyEvent.KEYCODE_BUTTON_THUMBL:
        case KeyEvent.KEYCODE_BUTTON_THUMBR:
        case KeyEvent.KEYCODE_BUTTON_START:
        case KeyEvent.KEYCODE_BUTTON_SELECT:
            return true;
        default:
            return false;
        }
    }

    @Override
    public boolean onGenericMotionEvent(MotionEvent event) {
        if ((event.getSource() & android.view.InputDevice.SOURCE_JOYSTICK) != 0
                && event.getAction() == MotionEvent.ACTION_MOVE) {
            float lx = deadzone(event.getAxisValue(MotionEvent.AXIS_X));
            float ly = deadzone(event.getAxisValue(MotionEvent.AXIS_Y));
            float rx = deadzone(event.getAxisValue(MotionEvent.AXIS_RX));
            float ry = deadzone(event.getAxisValue(MotionEvent.AXIS_RY));
            if (rx == 0.0f && ry == 0.0f) {
                rx = deadzone(event.getAxisValue(MotionEvent.AXIS_Z));
                ry = deadzone(event.getAxisValue(MotionEvent.AXIS_RZ));
            }
            nativeStick(lx, ly, rx, ry);
            return true;
        }
        return super.onGenericMotionEvent(event);
    }

    private static float deadzone(float value) {
        return Math.abs(value) < 0.15f ? 0.0f : value;
    }

    /* Called from the native main loop thread: shows the dialog on the UI
     * thread and blocks the caller until it closes. */
    public String keyboardDialog(final String hint, final String initial, final int maxLength,
                                 final boolean numbers, final boolean predictive) {
        final CountDownLatch latch = new CountDownLatch(1);
        final String[] result = { null };
        dialogOpen = true;
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                final EditText input = new EditText(MainActivity.this);
                input.setSingleLine(true);
                input.setTextColor(Color.WHITE);
                input.setHintTextColor(Color.LTGRAY);
                if (maxLength > 0)
                    input.setFilters(new InputFilter[] { new InputFilter.LengthFilter(maxLength) });
                input.setInputType(numbers
                        ? (InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_FLAG_DECIMAL)
                        : InputType.TYPE_CLASS_TEXT);
                input.setText(initial == null ? "" : initial);
                input.setSelection(input.getText().length());
                input.setHint(hint == null ? "" : hint);
                AlertDialog.Builder builder = new AlertDialog.Builder(MainActivity.this);
                builder.setTitle(hint == null ? "" : hint)
                        .setView(input)
                        .setPositiveButton(android.R.string.ok, new DialogInterface.OnClickListener() {
                            @Override
                            public void onClick(DialogInterface dialog, int which) {
                                result[0] = input.getText().toString();
                                dialogOpen = false;
                                latch.countDown();
                            }
                        })
                        .setNegativeButton(android.R.string.cancel, new DialogInterface.OnClickListener() {
                            @Override
                            public void onClick(DialogInterface dialog, int which) {
                                dialogOpen = false;
                                latch.countDown();
                            }
                        })
                        .setOnCancelListener(new DialogInterface.OnCancelListener() {
                            @Override
                            public void onCancel(DialogInterface dialog) {
                                dialogOpen = false;
                                latch.countDown();
                            }
                        });
                builder.show();
            }
        });
        try {
            latch.await();
        } catch (InterruptedException e) {
            dialogOpen = false;
            return null;
        }
        return result[0];
    }

    @Override
    public void surfaceCreated(SurfaceHolder holder) {
        nativeSurface(holder.getSurface());
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        nativeSurface(holder.getSurface());
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        nativeSurfaceDestroyed();
    }

    @Override
    protected void onPause() {
        nativeSurfaceDestroyed();
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (surfaceView != null && surfaceView.getHolder().getSurface().isValid())
            nativeSurface(surfaceView.getHolder().getSurface());
    }

    @Override
    protected void onDestroy() {
        if (created) {
            created = false;
            nativeDestroy();
        }
        super.onDestroy();
    }
}
