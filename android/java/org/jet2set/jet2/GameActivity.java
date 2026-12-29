package org.jet2set.jet2;

import android.os.Bundle;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewGroup;
import java.io.File;

// The game (libJet2.so) with the touch controls over it
public class GameActivity extends Jet2Activity {
    private TouchPad pad;

    @Override
    protected String library() {
        return "Jet2";
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (mLayout == null) return;   // SDL couldn't start, and says why
        if (getIntent().hasExtra("JSRF_SPECS")) {
            mLayout.addView(new Waiting(this, getIntent().getStringExtra("JSRF_SAVE")), new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            return;
        }
        pad = new TouchPad(this);
        mLayout.addView(pad, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }

    // Left while it finds the settings (host/specs.cpp): the launcher starts it again when the player is back
    @Override
    protected void onStop() {
        super.onStop();
        if (!getIntent().hasExtra("JSRF_SPECS")) return;
        new File(getIntent().getStringExtra("JSRF_SAVE"), "left").mkdir();
        finish();
    }

    // Report a Problem in the settings (host/sdlwindow.cpp): the report's path without .png and .txt
    public void shareReport(String path) {
        share("*/*", new File(path + ".png"), new File(path + ".txt"));
    }

    // Back opens the pause menu (Start). The system sends its key down and up at once, which the game would miss.
    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (event.getKeyCode() == KeyEvent.KEYCODE_BACK && pad != null && (event.getSource() & InputDevice.SOURCE_GAMEPAD) != InputDevice.SOURCE_GAMEPAD) {
            if (event.getAction() == KeyEvent.ACTION_UP) pad.pressStart();
            return true;
        }
        if (pad != null && event.getAction() == KeyEvent.ACTION_DOWN && fromPad(event.getSource())) pad.padUsed();
        return super.dispatchKeyEvent(event);
    }

    // A stick, D-pad or trigger pushed past halfway hides the touch controls, like a button press.
    private static final int[] AXES = { MotionEvent.AXIS_X, MotionEvent.AXIS_Y, MotionEvent.AXIS_Z, MotionEvent.AXIS_RZ,
        MotionEvent.AXIS_HAT_X, MotionEvent.AXIS_HAT_Y, MotionEvent.AXIS_LTRIGGER, MotionEvent.AXIS_RTRIGGER };

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent event) {
        if (pad != null && fromPad(event.getSource()) && event.getActionMasked() == MotionEvent.ACTION_MOVE)
            for (int axis : AXES)
                if (Math.abs(event.getAxisValue(axis)) > 0.5f) {
                    pad.padUsed();
                    break;
                }
        return super.dispatchGenericMotionEvent(event);
    }

    private static boolean fromPad(int source) {
        return (source & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
            || (source & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK;
    }
}
