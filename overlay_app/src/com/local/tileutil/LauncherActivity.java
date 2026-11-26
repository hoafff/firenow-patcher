package com.local.tileutil;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class LauncherActivity extends Activity {

    private TextView statusTv;
    private TextView btnOverlay;
    private TextView btnStart;
    private TextView btnStop;
    private Handler mainHandler;
    private ExecutorService exec;
    private boolean checking = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mainHandler = new Handler(Looper.getMainLooper());
        exec = Executors.newSingleThreadExecutor();

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER_VERTICAL);
        root.setBackgroundColor(UiHelper.C_BG_PANEL);
        int pad = UiHelper.dp(this, 22);
        root.setPadding(pad, pad, pad, pad);

        TextView title = new TextView(this);
        title.setText("FNP Panel v4.6.2");
        title.setTextColor(UiHelper.C_CYAN);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 22);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        root.addView(title);

        TextView sub = new TextView(this);
        sub.setText("External Root Overlay cho com.dxx.firenow v5.4.1 (1670)\nLõi: /data/adb/fnp/fnp (/proc/<pid>/mem, không ptrace)");
        sub.setTextColor(UiHelper.C_TEXT_SUB);
        sub.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        sub.setPadding(0, UiHelper.dp(this, 6), 0, UiHelper.dp(this, 18));
        root.addView(sub);

        statusTv = new TextView(this);
        statusTv.setTextColor(UiHelper.C_TEXT_MAIN);
        statusTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        statusTv.setPadding(UiHelper.dp(this, 12), UiHelper.dp(this, 10), UiHelper.dp(this, 12), UiHelper.dp(this, 10));
        statusTv.setBackground(UiHelper.roundedStroke(this, UiHelper.C_BG_CARD, UiHelper.C_BORDER, 1, 10));
        root.addView(statusTv, lpBottom(16));

        btnOverlay = UiHelper.pillButton(this, "1. Cấp quyền hiển thị trên ứng dụng khác",
            UiHelper.C_AMBER_DARK, UiHelper.C_TEXT_MAIN, 14, 12, 13.5f);
        btnOverlay.setOnClickListener(v -> {
            Intent i = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                Uri.parse("package:" + getPackageName()));
            startActivity(i);
        });
        root.addView(btnOverlay, lpBottom(10));

        btnStart = UiHelper.pillButton(this, "2. Cấp Root & Mở nút nổi FNP",
            UiHelper.C_CYAN_DARK, UiHelper.C_TEXT_MAIN, 14, 12, 14);
        btnStart.setOnClickListener(v -> startWithRootCheck());
        root.addView(btnStart, lpBottom(10));

        btnStop = UiHelper.pillButton(this, "Tắt hẳn nút nổi (Giữ patch đang bật)",
            UiHelper.C_BG_PILL, UiHelper.C_TEXT_SUB, 14, 10, 12.5f);
        btnStop.setOnClickListener(v -> {
            Intent i = new Intent(this, OverlayService.class).setAction(OverlayService.ACTION_STOP);
            startService(i);
            statusTv.setText("Đã tắt hẳn dịch vụ nút nổi.");
        });
        root.addView(btnStop, lpBottom(0));

        setContentView(root);
    }

    @Override
    protected void onResume() {
        super.onResume();
        updateUiState();
    }

    @Override
    protected void onDestroy() {
        if (exec != null) exec.shutdownNow();
        super.onDestroy();
    }

    private void updateUiState() {
        boolean canOverlay = Settings.canDrawOverlays(this);
        if (!canOverlay) {
            statusTv.setText("Bước 1: Cần cấp quyền \"Hiển thị trên các ứng dụng khác\" cho FNP Panel.");
            btnOverlay.setVisibility(android.view.View.VISIBLE);
            UiHelper.setEnabledAlpha(btnStart, false);
        } else {
            btnOverlay.setVisibility(android.view.View.GONE);
            UiHelper.setEnabledAlpha(btnStart, !checking);
            if (OverlayService.isRunning) {
                Intent svc = new Intent(this, OverlayService.class)
                    .setAction(OverlayService.ACTION_SHOW_PANEL);
                startForegroundService(svc);
                finish();
                return;
            }
            boolean autoLaunch = getSharedPreferences("fnp_prefs", MODE_PRIVATE)
                .getBoolean("root_ready", false);
            if (autoLaunch && !checking) {
                startWithRootCheck();
                return;
            }
            if (!checking) {
                statusTv.setText("Đã có quyền hiển thị nổi.\nBấm nút bên dưới (và chọn CẤP PHÉP Mãi mãi ở hộp thoại Magisk lần đầu).");
            }
        }
    }

    private void startWithRootCheck() {
        if (checking) return;
        if (!Settings.canDrawOverlays(this)) {
            updateUiState();
            return;
        }
        checking = true;
        UiHelper.setEnabledAlpha(btnStart, false);
        statusTv.setText("Đang kiểm tra quyền Root & /data/adb/fnp/fnp...\n(Bấm CẤP PHÉP trên hộp thoại Magisk nếu hiện lên.)");

        exec.execute(() -> {
            FnpClient.ExecResult res = FnpClient.checkRootAndBinary();
            boolean ok = (res.exitCode == 0 && res.stdout.contains("OK_ROOT"));
            mainHandler.post(() -> {
                checking = false;
                UiHelper.setEnabledAlpha(btnStart, true);
                if (ok) {
                    getSharedPreferences("fnp_prefs", MODE_PRIVATE)
                        .edit().putBoolean("root_ready", true).apply();
                    Intent svc = new Intent(LauncherActivity.this, OverlayService.class)
                        .setAction(OverlayService.ACTION_SHOW_PANEL);
                    startForegroundService(svc);
                    finish();
                } else {
                    getSharedPreferences("fnp_prefs", MODE_PRIVATE)
                        .edit().putBoolean("root_ready", false).apply();
                    statusTv.setText("Chưa có quyền Root hoặc thiếu /data/adb/fnp/fnp.\n"
                        + "Chi tiết: " + res.bestMessage()
                        + "\nNếu trước đó bấm nhầm Từ chối, mở Magisk -> Siêu người dùng để bật lại FNP Panel.");
                }
            });
        });
    }

    private LinearLayout.LayoutParams lpBottom(int bottomDp) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = UiHelper.dp(this, bottomDp);
        return lp;
    }
}
