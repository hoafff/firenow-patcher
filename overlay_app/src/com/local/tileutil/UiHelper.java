package com.local.tileutil;

import android.content.Context;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.widget.TextView;

public final class UiHelper {

    // Slate dark palette
    public static final int C_BG_PANEL     = Color.parseColor("#EE0F172A");
    public static final int C_BG_HEADER    = Color.parseColor("#FF162033");
    public static final int C_BG_CARD      = Color.parseColor("#FF1E293B");
    public static final int C_BG_CARD_ON   = Color.parseColor("#FF13313B");
    public static final int C_BG_PILL      = Color.parseColor("#FF273449");
    public static final int C_BORDER       = Color.parseColor("#FF334155");
    public static final int C_CYAN         = Color.parseColor("#FF22D3EE");
    public static final int C_CYAN_DARK    = Color.parseColor("#FF0E7490");
    public static final int C_GREEN        = Color.parseColor("#FF10B981");
    public static final int C_GREEN_DARK   = Color.parseColor("#FF065F46");
    public static final int C_AMBER        = Color.parseColor("#FFF59E0B");
    public static final int C_AMBER_DARK   = Color.parseColor("#FF78350F");
    public static final int C_RED          = Color.parseColor("#FFEF4444");
    public static final int C_RED_DARK     = Color.parseColor("#FF7F1D1D");
    public static final int C_TEXT_MAIN    = Color.parseColor("#FFF8FAFC");
    public static final int C_TEXT_SUB     = Color.parseColor("#FF94A3B8");

    public static int dp(Context ctx, float dp) {
        return Math.round(TypedValue.applyDimension(
            TypedValue.COMPLEX_UNIT_DIP, dp, ctx.getResources().getDisplayMetrics()));
    }

    public static GradientDrawable rounded(Context ctx, int fillColor, int radiusDp) {
        GradientDrawable gd = new GradientDrawable();
        gd.setColor(fillColor);
        gd.setCornerRadius(dp(ctx, radiusDp));
        return gd;
    }

    public static GradientDrawable roundedStroke(Context ctx, int fillColor, int strokeColor,
                                                 int strokeWidthDp, int radiusDp) {
        GradientDrawable gd = new GradientDrawable();
        gd.setColor(fillColor);
        gd.setStroke(dp(ctx, strokeWidthDp), strokeColor);
        gd.setCornerRadius(dp(ctx, radiusDp));
        return gd;
    }

    public static GradientDrawable circleStroke(Context ctx, int fillColor, int strokeColor, int strokeWidthDp) {
        GradientDrawable gd = new GradientDrawable();
        gd.setShape(GradientDrawable.OVAL);
        gd.setColor(fillColor);
        gd.setStroke(dp(ctx, strokeWidthDp), strokeColor);
        return gd;
    }

    public static TextView pillButton(Context ctx, String text, int bgColor, int textColor,
                                      int hPadDp, int vPadDp, float textSp) {
        TextView tv = new TextView(ctx);
        tv.setText(text);
        tv.setTextColor(textColor);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, textSp);
        tv.setTypeface(Typeface.DEFAULT_BOLD);
        tv.setGravity(Gravity.CENTER);
        tv.setPadding(dp(ctx, hPadDp), dp(ctx, vPadDp), dp(ctx, hPadDp), dp(ctx, vPadDp));
        tv.setBackground(rounded(ctx, bgColor, 8));
        tv.setClickable(true);
        return tv;
    }

    public static void setEnabledAlpha(View v, boolean enabled) {
        v.setEnabled(enabled);
        v.setAlpha(enabled ? 1.0f : 0.45f);
    }
}
