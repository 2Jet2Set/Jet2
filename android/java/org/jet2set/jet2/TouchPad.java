package org.jet2set.jet2;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.hardware.input.InputManager;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import org.libsdl.app.SDLActivity;

// The touch controls, drawn over the game. The free space on the left half is the left stick, which starts where the
// finger lands. The free space on the right half is the right stick, moved by as much as the finger moves. Shuffle is
// a button because a thumb can't click the stick it's holding.
//
// They show while no gamepad is connected, or after a touch until the gamepad is used again (padUsed). Their state
// goes to the game as a pad's (host/posix/pads.cpp).
public class TouchPad extends View implements InputManager.InputDeviceListener {
    // button numbers from host/pads.h
    private static final int A = 0, B = 1, X = 2, Y = 3, LB = 4, RB = 5, LT = 6, RT = 7, START = 9, L3 = 10, R3 = 11,
        UP = 12, DOWN = 13, LEFT = 14, RIGHT = 15, CHAT = 16;
    private static final int PAD = -1, MOVE = -2, LOOK = -3, NONE = -4;

    static native void nativeTouch(int buttons, int lx, int ly, int rx, int ry);
    static native void nativeDrag(float down);   // in screen heights, for scrolling the chat while a line is typed
    static native void nativeShown(boolean shown, float keyboard);   // the keyboard's height, in screen heights
    static native boolean nativeMenu();
    static native int nativeJoin();   // 1: an event can be joined, 2: left again, 3: also started late, 4: the tournament can be watched, 5: is watched

    private static class Button {
        final int id;
        final String label;
        final float x, y, r;   // in screen heights; negative x is from the right
        final int colour;

        Button(int id, String label, float x, float y, float r, int colour) {
            this.id = id;
            this.label = label;
            this.x = x;
            this.y = y;
            this.r = r;
            this.colour = colour;
        }
    }

    private static final int WHITE = 0xFFFFFF;
    private static final float TOP = 0.07f;
    private static final Button[] BUTTONS = {
        // right thumb: face buttons named as in the game's hints, the others by what they do
        new Button(A, "A", -0.17f, 0.80f, 0.105f, 0x7AD04A), new Button(B, "B", -0.115f, 0.575f, 0.080f, 0xE8503A),
        new Button(X, "X", -0.40f, 0.86f, 0.080f, 0x4A90E8), new Button(Y, "Y", -0.345f, 0.635f, 0.080f, 0xF2C230),
        new Button(RT, "SPRAY", -0.33f, 0.42f, 0.085f, WHITE), new Button(L3, "SHUFFLE", -0.56f, 0.70f, 0.080f, WHITE),
        new Button(LT, "CAM", -0.115f, 0.425f, 0.058f, WHITE),
        // from the top left corner: Start, chat, then for play next song, HUD and free camera (host/input.cpp)
        new Button(START, "START", 0.080f, TOP, 0.046f, WHITE), new Button(CHAT, "CHAT", 0.195f, TOP, 0.046f, WHITE),
        new Button(R3, "SONG", 0.310f, TOP, 0.046f, WHITE), new Button(RB, "HUD", 0.425f, TOP, 0.046f, WHITE),
        new Button(LB, "FLY", 0.540f, TOP, 0.046f, WHITE),
    };
    // D-pad down in play, while a race or a Tag gathers its players
    private static final Button JOIN = new Button(DOWN, "JOIN", 0.655f, TOP, 0.046f, 0x7AD04A), LEAVE = new Button(DOWN, "LEAVE", 0.655f, TOP, 0.046f, WHITE),
        WATCH = new Button(DOWN, "WATCH", 0.655f, TOP, 0.046f, 0x7AD04A);
    // D-pad right, for a race's handicap
    private static final Button HCAP = new Button(RIGHT, "HCAP", 0.770f, TOP, 0.046f, 0xF2C230), NEXT = new Button(RIGHT, "NEXT", 0.770f, TOP, 0.046f, 0xF2C230);
    private static final float PAD_X = 0.16f, PAD_Y = 0.26f, PAD_R = 0.11f, STICK_R = 0.16f;

    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final InputManager input;
    private final int[] what = new int[64];   // by pointer id: a button's number, PAD, MOVE, LOOK or NONE
    private float moveX, moveY, moveToX, moveToY, lookX, lookY;
    private int padBits;
    private boolean moving, shown = true, chatDown, startHeld;
    private Button join;   // JOIN, LEAVE, WATCH or null
    private Button late;   // HCAP, NEXT or null
    private boolean menu = true;   // the D-pad is only there in menus: in play the score and the race are in its place
    private float keyboard;
    private boolean pad, always = true;   // pad: a gamepad is connected; always: a touch still brings the controls back

    public TouchPad(Context context) {
        super(context);
        input = (InputManager) context.getSystemService(Context.INPUT_SERVICE);
        java.util.Arrays.fill(what, NONE);
        paint.setTypeface(Typeface.DEFAULT_BOLD);
        paint.setTextAlign(Paint.Align.CENTER);
        setFocusable(false);
        // touch=0: the controls stay hidden while a gamepad is connected
        java.io.File home = context.getExternalFilesDir(null);
        if (home == null) home = context.getFilesDir();
        try (java.io.BufferedReader ini = new java.io.BufferedReader(new java.io.FileReader(new java.io.File(home, "jsrf.ini")))) {
            for (String line; (line = ini.readLine()) != null;)
                if (line.trim().equals("touch=0")) always = false;
        } catch (Exception e) {
            // no settings yet
        }
    }

    @Override
    protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        input.registerInputDeviceListener(this, null);
        lookForPads();
        watch.run();
    }

    private final Runnable watch = new Runnable() {
        @Override
        public void run() {
            if (menu != nativeMenu()) {
                menu = !menu;
                if (!menu) padBits = 0;
                send();
                invalidate();
            }
            int event = nativeJoin();
            Button now = event == 1 ? JOIN : event == 4 ? WATCH : event >= 2 ? LEAVE : null, right = event == 3 ? HCAP : event == 5 ? NEXT : null;
            if (now != join || right != late) {
                join = now;
                late = right;
                invalidate();
            }
            postDelayed(this, 100);
        }
    };

    @Override
    public android.view.WindowInsets onApplyWindowInsets(android.view.WindowInsets insets) {
        float covered = insets.getInsets(android.view.WindowInsets.Type.ime()).bottom / (float) Math.max(getHeight(), 1);
        if (covered != keyboard) {
            keyboard = covered;
            release();
            invalidate();
        }
        return super.onApplyWindowInsets(insets);
    }

    @Override
    protected void onDetachedFromWindow() {
        removeCallbacks(watch);
        input.unregisterInputDeviceListener(this);
        super.onDetachedFromWindow();
    }

    @Override public void onInputDeviceAdded(int id) { lookForPads(); }
    @Override public void onInputDeviceRemoved(int id) { lookForPads(); }
    @Override public void onInputDeviceChanged(int id) { lookForPads(); }

    private void lookForPads() {
        pad = false;
        for (int id : InputDevice.getDeviceIds()) {
            InputDevice device = InputDevice.getDevice(id);
            pad |= device != null && !device.isVirtual() && device.isExternal() && (device.getSources() & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD;
        }
        shown = !pad;
        release();
        invalidate();
    }

    // Hides the controls again
    void padUsed() {
        if (!shown) return;
        shown = false;
        release();
        invalidate();
    }

    private void release() {
        java.util.Arrays.fill(what, NONE);
        moving = false;
        padBits = 0;
        lookX = lookY = 0;
        send();
    }

    private float cx(Button b) { return b.x * getHeight() + (b.x < 0 ? getWidth() : 0); }

    private float cy(Button b) { return b.y * getHeight(); }

    private boolean there(Button b) { return !menu || b.id != R3 && b.id != RB && b.id != LB; }

    private boolean on(Button b, float x, float y) { return there(b) && Math.hypot(x - cx(b), y - cy(b)) < b.r * getHeight() * 1.15f; }

    private int find(float x, float y) {
        if (keyboard > 0) return LOOK;
        float h = getHeight();
        for (Button b : BUTTONS)
            if (on(b, x, y)) return b.id;
        if (join != null && on(join, x, y)) return DOWN;
        if (late != null && on(late, x, y)) return RIGHT;
        if (menu && Math.hypot(x - PAD_X * h, y - PAD_Y * h) < PAD_R * h * 1.1f) return PAD;
        return x < getWidth() / 2f ? MOVE : LOOK;
    }

    private void pad(float x, float y) {
        float h = getHeight(), dx = x - PAD_X * h, dy = y - PAD_Y * h;
        padBits = 0;
        if (Math.hypot(dx, dy) < 0.025f * h) return;
        double turn = Math.atan2(dy, dx) / (Math.PI / 4);
        int eighth = (int) Math.round(turn) & 7;   // 0 is right, then clockwise
        if (eighth == 7 || eighth <= 1) padBits |= 1 << RIGHT;
        if (eighth >= 1 && eighth <= 3) padBits |= 1 << DOWN;
        if (eighth >= 3 && eighth <= 5) padBits |= 1 << LEFT;
        if (eighth >= 5) padBits |= 1 << UP;
    }

    private static int axis(float v) { return Math.round(Math.max(-1, Math.min(1, v)) * 32767); }

    private void send() {
        nativeShown(shown, keyboard);
        int buttons = padBits | (startHeld ? 1 << START : 0);
        boolean chat = false;
        for (int id : what) {
            if (id == CHAT) chat = true;
            else if (id >= 0) buttons |= 1 << id;
        }
        if (chat != chatDown) {   // the chat button is T on a keyboard, which opens the phone's
            chatDown = chat;
            if (chat) SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_T);
            else SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_T);
        }
        float reach = STICK_R * Math.max(getHeight(), 1), dx = 0, dy = 0;
        if (moving) {
            dx = (moveToX - moveX) / reach;
            dy = (moveToY - moveY) / reach;
            float far = (float) Math.hypot(dx, dy);
            if (far > 1) {
                dx /= far;
                dy /= far;
            }
        }
        nativeTouch(buttons, axis(dx), axis(-dy), axis(lookX), axis(-lookY));
    }

    void pressStart() {
        startHeld = true;
        send();
        postDelayed(() -> {
            startHeld = false;
            send();
        }, 120);
    }

    private final float[] lastX = new float[64], lastY = new float[64];
    // follows the finger's speed, and centres when it rests
    private final Runnable rest = () -> {
        lookX = lookY = 0;
        send();
    };

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        int source = event.getSource();
        if ((source & InputDevice.SOURCE_MOUSE) == InputDevice.SOURCE_MOUSE) return false;   // SDL uses it for mouse look
        if (!shown) {
            if (!always && pad) return true;   // used up, so it doesn't act as the mouse either
            shown = true;   // touched while a gamepad is connected
            invalidate();
        }
        int index = event.getActionIndex(), id = event.getPointerId(index) & 63;
        switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                float x = event.getX(index), y = event.getY(index);
                int found = find(x, y);
                if (found == MOVE) {
                    if (moving) found = NONE;
                    else {
                        moving = true;
                        moveX = moveToX = x;
                        moveY = moveToY = y;
                    }
                }
                if (found == PAD) pad(x, y);
                what[id] = found;
                lastX[id] = x;
                lastY[id] = y;
                if (found >= 0) performHapticFeedback(android.view.HapticFeedbackConstants.KEYBOARD_TAP);
                break;
            }
            case MotionEvent.ACTION_MOVE:
                for (int i = 0; i < event.getPointerCount(); i++) {
                    int p = event.getPointerId(i) & 63;
                    float x = event.getX(i), y = event.getY(i);
                    if (what[p] < 0) nativeDrag((y - lastY[p]) / Math.max(getHeight(), 1));
                    if (what[p] == MOVE) {
                        moveToX = x;
                        moveToY = y;
                    } else if (what[p] == PAD) {
                        pad(x, y);
                    } else if (what[p] == LOOK) {
                        float unit = 0.02f * getHeight();
                        lookX = (x - lastX[p]) / unit;
                        lookY = (y - lastY[p]) / unit;
                        removeCallbacks(rest);
                        postDelayed(rest, 50);
                    } else if (what[p] >= 0) {
                        int now = find(x, y);   // a thumb can slide from one button to the next
                        if (now >= 0 && now != CHAT && what[p] != CHAT) what[p] = now;
                    }
                    lastX[p] = x;
                    lastY[p] = y;
                }
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
                if (what[id] == MOVE) moving = false;
                if (what[id] == PAD) padBits = 0;
                if (what[id] == LOOK) lookX = lookY = 0;
                what[id] = NONE;
                break;
            case MotionEvent.ACTION_CANCEL:
                release();
                break;
        }
        send();
        invalidate();
        return true;
    }

    private void draw(Canvas canvas, Button b) {
        float h = getHeight();
        boolean down = false;
        for (int id : what) down |= id == b.id;
        circle(canvas, cx(b), cy(b), b.r * h, b.colour, down);
        paint.setStyle(Paint.Style.FILL);
        paint.setColor((down ? 0xFF000000 : 0xC0000000) | WHITE);
        paint.setTextSize(b.r * h * Math.min(0.9f, 2.3f / b.label.length()));
        canvas.drawText(b.label, cx(b), cy(b) - (paint.ascent() + paint.descent()) / 2, paint);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        if (!shown || keyboard > 0) return;
        float h = getHeight();
        for (Button b : BUTTONS)
            if (there(b)) draw(canvas, b);
        if (join != null) draw(canvas, join);
        if (late != null) draw(canvas, late);
        if (menu) circle(canvas, PAD_X * h, PAD_Y * h, PAD_R * h, WHITE, false);
        int[] bits = { RIGHT, DOWN, LEFT, UP };
        for (int i = 0; menu && i < 4; i++) {
            double turn = Math.PI / 2 * i;
            circle(canvas, PAD_X * h + (float) Math.cos(turn) * PAD_R * h * 0.62f, PAD_Y * h + (float) Math.sin(turn) * PAD_R * h * 0.62f,
                   PAD_R * h * 0.24f, WHITE, (padBits & 1 << bits[i]) != 0);
        }
        float x = moving ? moveX : 0.28f * h, y = moving ? moveY : 0.68f * h, r = STICK_R * h;
        circle(canvas, x, y, r, WHITE, false);
        float dx = moving ? moveToX - moveX : 0, dy = moving ? moveToY - moveY : 0, far = (float) Math.hypot(dx, dy);
        if (far > r) {
            dx *= r / far;
            dy *= r / far;
        }
        circle(canvas, x + dx, y + dy, r * 0.45f, WHITE, moving);
    }

    private void circle(Canvas canvas, float x, float y, float r, int colour, boolean down) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor((down ? 0x90000000 : 0x28000000) | colour);
        canvas.drawCircle(x, y, r, paint);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(Math.max(2, r * 0.05f));
        paint.setColor(0x90000000 | colour);
        canvas.drawCircle(x, y, r, paint);
    }
}
