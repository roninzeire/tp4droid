package io.github.cricastrocoli.tp4droid;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import org.libsdl.app.R;

// The opening screen: credits for the port and the free software it is built on, and the
// trademark notice, shown when the launcher's Play starts the game (the game's ROM path
// and the touch settings go on to it as extras). Any button or a tap
// continues; it also moves on by itself. The Mega Drive game, made apart from the SNES ones,
// has its own credits and colours. The author's channel is shown on both.
// The launcher's settings go on to the game.
public class CreditsActivity extends Activity {
    private static final long AUTO_CONTINUE_MS = 15000;

    private final Handler handler = new Handler(Looper.getMainLooper());
    private boolean done;
    private TextView cont;
    private float uiScale = 1f;  // as in the launcher: smaller on screens under 450 x 820 dp

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        android.util.DisplayMetrics m = new android.util.DisplayMetrics();
        getWindowManager().getDefaultDisplay().getRealMetrics(m);
        uiScale = Math.max(0.7f, Math.min(1f, Math.min(Math.min(m.widthPixels, m.heightPixels) / m.density / 450f,
                Math.max(m.widthPixels, m.heightPixels) / m.density / 820f)));
        String rom = getIntent().getStringExtra(GameActivity.EXTRA_ROM);
        boolean md = rom != null && Roms.isMdFile(rom);
        // Everything in one column; on a low screen the channel goes beside "Built on", and
        // what still doesn't fit is made smaller. The Mega Drive game's "Built on" is one short
        // line, which would leave a hole beside the channel: always one column there.
        LinearLayout column = build(md, false);
        if (heightOf(column, m.widthPixels) > m.heightPixels) column = build(md, !md);
        for (int i = 0; i < 6 && heightOf(column, m.widthPixels) > m.heightPixels; i++) {
            uiScale *= 0.94f;
            column = build(md, !md);
        }
        blink(cont);

        setContentView(column);
        hideSystemBars();
        column.setAlpha(0f);
        column.animate().alpha(1f).setDuration(500);
        handler.postDelayed(this::startGame, AUTO_CONTINUE_MS);
    }

    private LinearLayout build(boolean md, boolean sideBySide) {
        LinearLayout column = new LinearLayout(this);
        column.setOrientation(LinearLayout.VERTICAL);
        column.setGravity(Gravity.CENTER);
        column.setBackgroundColor(md ? Color.rgb(8, 10, 22) : Color.rgb(18, 9, 32));
        int accent = md ? Color.rgb(90, 160, 255) : Color.rgb(255, 160, 70);
        column.setPadding(dp(48), dp(16), dp(48), dp(16));

        ImageView logo = new ImageView(this);
        android.graphics.drawable.BitmapDrawable art = (android.graphics.drawable.BitmapDrawable) getDrawable(R.drawable.logo);
        if (art != null) art.setFilterBitmap(false);  // sharp pixels
        logo.setImageDrawable(art);
        logo.setScaleType(ImageView.ScaleType.FIT_CENTER);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(dp(md ? 64 : 84), dp(md ? 64 : 84));
        lp.gravity = Gravity.CENTER_HORIZONTAL;
        lp.bottomMargin = dp(6);
        column.addView(logo, lp);
        column.addView(text(R.string.credits_title, 30, Color.rgb(250, 240, 230), true, 0));
        if (md) column.addView(text(R.string.credits_md_title, 17, accent, true, dp(2)));
        column.addView(text(md ? R.string.credits_md_port : R.string.credits_port, 16, Color.rgb(236, 222, 230), false, dp(10)));

        LinearLayout builtOn = new LinearLayout(this);
        builtOn.setOrientation(LinearLayout.VERTICAL);
        if (md) {  // in one line
            TextView line = text(R.string.credits_md_built_on, 13, Color.rgb(200, 186, 210), false, 0);
            String title = getString(R.string.credits_built_on_title);
            android.text.SpannableString all = new android.text.SpannableString(title + "  " + getString(R.string.credits_md_built_on));
            all.setSpan(new android.text.style.ForegroundColorSpan(accent), 0, title.length(), 0);
            all.setSpan(new android.text.style.StyleSpan(Typeface.BOLD), 0, title.length(), 0);
            line.setText(all);
            builtOn.addView(line);
        } else {
            builtOn.addView(text(R.string.credits_built_on_title, 14, accent, true, 0));
            builtOn.addView(text(R.string.credits_built_on, 13, Color.rgb(200, 186, 210), false, dp(4)));
        }

        LinearLayout support = new LinearLayout(this);
        support.setOrientation(LinearLayout.VERTICAL);
        support.addView(text(R.string.credits_support_title, 14, accent, true, 0));
        ImageView channel = new ImageView(this);  // the author's channel
        channel.setImageResource(R.drawable.cricas);
        channel.setAdjustViewBounds(true);
        channel.setContentDescription("Cricas Gaming Bits");
        LinearLayout.LayoutParams size = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, dp(md ? 80 : 92));
        size.gravity = Gravity.CENTER_HORIZONTAL;
        size.topMargin = dp(6);
        support.addView(channel, size);
        support.addView(text(R.string.credits_support, 15, Color.rgb(250, 240, 230), true, dp(4)));

        LinearLayout both = new LinearLayout(this);
        both.setOrientation(sideBySide ? LinearLayout.HORIZONTAL : LinearLayout.VERTICAL);
        both.setGravity(Gravity.CENTER);
        both.setBaselineAligned(false);  // or the taller part is pushed down and cut
        for (LinearLayout part : new LinearLayout[]{builtOn, support}) {
            LinearLayout.LayoutParams place = sideBySide
                    ? new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1)
                    : new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            if (!sideBySide) place.topMargin = dp(md ? 12 : 16);
            both.addView(part, place);
        }
        LinearLayout.LayoutParams row = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        // (side by side the margin is the row's: on centred parts it would push them down and cut them)
        if (sideBySide) row.topMargin = dp(16);
        column.addView(both, row);

        column.addView(text(md ? R.string.credits_md_notice : R.string.credits_notice, 12, Color.rgb(150, 136, 165), false, dp(16)));
        cont = text(R.string.credits_continue, 13, Color.rgb(250, 240, 230), true, dp(16));
        column.addView(cont);
        return column;
    }

    private static int heightOf(View v, int width) {
        v.measure(View.MeasureSpec.makeMeasureSpec(width, View.MeasureSpec.EXACTLY),
                View.MeasureSpec.makeMeasureSpec(0, View.MeasureSpec.UNSPECIFIED));
        return v.getMeasuredHeight();
    }

    private void blink(TextView t) {
        t.animate().alpha(0.35f).setDuration(900).withEndAction(new Runnable() {
            @Override public void run() {
                if (done) return;
                float next = t.getAlpha() < 0.5f ? 1f : 0.35f;
                t.animate().alpha(next).setDuration(900).withEndAction(this);
            }
        });
    }

    private TextView text(int id, int sp, int color, boolean bold, int topMargin) {
        TextView t = new TextView(this);
        t.setText(id);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp * uiScale);
        t.setTextColor(color);
        t.setGravity(Gravity.CENTER);
        t.setLineSpacing(0, 1.25f);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.topMargin = topMargin;
        t.setLayoutParams(lp);
        return t;
    }

    private int dp(int v) {
        return Math.round(v * getResources().getDisplayMetrics().density * uiScale);
    }

    private void hideSystemBars() {
        if (android.os.Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.systemBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        }
    }

    private void startGame() {
        if (done) return;
        done = true;
        handler.removeCallbacksAndMessages(null);
        Intent game = new Intent(this, GameActivity.class);
        if (getIntent().getExtras() != null) game.putExtras(getIntent().getExtras());
        startActivity(game);
        overridePendingTransition(android.R.anim.fade_in, android.R.anim.fade_out);
        finish();
    }

    // Any controller or keyboard button continues (on release, so the press doesn't reach
    // the game), as does a tap.
    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        startGame();
        return true;
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        return true;
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        if (event.getAction() == MotionEvent.ACTION_UP) startGame();
        return true;
    }
}
