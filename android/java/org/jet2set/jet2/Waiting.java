package org.jet2set.jet2;

import android.app.Activity;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.view.View;
import android.view.WindowInsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

// Over the game while it compiles its shaders and finds the settings for this device (host/specs.cpp), which writes how
// far it is into a file. The same words as the launcher's.
public class Waiting extends View {
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path file;
    private int progress = 1000;   // the step times 1000, and thousandths of it

    public Waiting(Activity activity, String folder) {
        super(activity);
        file = Paths.get(folder, "progress");
        paint.setTypeface(Typeface.DEFAULT_BOLD);
        paint.setTextAlign(Paint.Align.CENTER);
    }

    @Override
    protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        getWindowInsetsController().hide(WindowInsets.Type.systemBars());
    }

    @Override
    protected void onDraw(Canvas canvas) {
        try {
            progress = Integer.parseInt(new String(Files.readAllBytes(file)).trim());
        } catch (Exception e) {
            // not there yet, or half written: the last one stands
        }
        float w = getWidth(), h = getHeight(), left = w * 0.2f, done = progress % 1000 / 1000f;
        canvas.drawColor(0xFF2CB5A0);
        paint.setColor(0xFF000000);
        paint.setTextSize(h * 0.055f);
        canvas.drawText(progress < 2000 ? "Please wait for Jet2 to compile its shaders..." : "Please wait 30 seconds for Jet2 to optimize your settings...", w / 2, h * 0.47f, paint);
        paint.setColor(0x40000000);
        canvas.drawRect(left, h * 0.54f, w - left, h * 0.58f, paint);
        paint.setColor(0xFF000000);
        canvas.drawRect(left, h * 0.54f, left + (w - 2 * left) * done, h * 0.58f, paint);
        postInvalidateDelayed(100);
    }
}
