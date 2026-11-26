package com.local.tileutil;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.graphics.Typeface;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.Process;
import android.provider.Settings;
import android.text.TextUtils;
import android.util.DisplayMetrics;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class OverlayService extends Service {

    public static final String ACTION_SHOW_PANEL = "com.local.tileutil.SHOW_PANEL";
    public static final String ACTION_SHOW_BUBBLE = "com.local.tileutil.SHOW_BUBBLE";
    public static final String ACTION_STOP = "com.local.tileutil.STOP";

    public static volatile boolean isRunning = false;

    private static final String CHANNEL_ID = "fnp_overlay_ch";
    private static final int NOTIF_ID = 4610;
    private static final String PREFS_NAME = "fnp_panel_state";

    private WindowManager wm;
    private Handler mainHandler;
    private ExecutorService exec;
    private DiagLogger diagLog;

    private View bubbleView;
    private TextView bubbleLabel;
    private WindowManager.LayoutParams bubbleParams;
    private boolean bubbleAdded = false;

    private LinearLayout panelRoot;
    private WindowManager.LayoutParams panelParams;
    private boolean panelAdded = false;
    private boolean panelFocusable = false;

    private TextView headerStatusTv;
    private TextView noticeBarTv;
    private LinearLayout confirmBar;
    private TextView confirmMsgTv;
    private Runnable pendingConfirmAction;
    private LinearLayout inputBar;
    private TextView inputPromptTv;
    private EditText inputEdit;
    private InputSubmitCallback pendingInputCallback;
    private LinearLayout tabGridHost;
    private LinearLayout contentHost;
    private ScrollView contentScroll;

    private int activeTab = 0; // 0=Combo, 1..5=GROUPS[0..4], 6=Hệ thống
    private boolean busy = false;
    private FnpClient.StateSnapshot state = new FnpClient.StateSnapshot();
    private FnpClient.EnvHealth envHealth = new FnpClient.EnvHealth();

    private int knownGamePid = -1;
    private boolean pidRestartBanner = false;
    private String lastAppliedKind = "";  // "preset" or "combo"
    private String lastAppliedKey = "";   // e.g. "safe" or "nomal"
    private String lastAppliedLabel = ""; // e.g. "PvE An Toàn" or "nomal"

    private final Runnable autoHideNoticeTask = () -> {
        if (noticeBarTv != null) noticeBarTv.setVisibility(View.GONE);
    };

    private final Runnable autoDimBubbleTask = () -> {
        if (bubbleView != null && bubbleAdded) {
            bubbleView.setAlpha(0.45f);
        }
    };

    private interface InputSubmitCallback {
        void onSubmit(String text);
    }

    @Override
    public void onCreate() {
        super.onCreate();
        isRunning = true;
        wm = (WindowManager) getSystemService(WINDOW_SERVICE);
        mainHandler = new Handler(Looper.getMainLooper());
        exec = Executors.newSingleThreadExecutor();
        diagLog = new DiagLogger(this);
        loadLastAppliedPrefs();
        startForegroundNotification();
        buildBubbleView();
        buildPanelView();
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        String act = (intent != null) ? intent.getAction() : null;
        if (ACTION_STOP.equals(act)) {
            shutdownCompletely();
            return START_NOT_STICKY;
        }
        if (!Settings.canDrawOverlays(this)) {
            shutdownCompletely();
            return START_NOT_STICKY;
        }
        if (ACTION_SHOW_PANEL.equals(act)) {
            showPanel();
        } else {
            showBubble();
            refreshStateAsync(null);
        }
        return START_NOT_STICKY;
    }

    @Override
    public void onConfigurationChanged(Configuration newConfig) {
        super.onConfigurationChanged(newConfig);
        clampWindowPositions();
    }

    @Override
    public void onDestroy() {
        isRunning = false;
        if (mainHandler != null) {
            mainHandler.removeCallbacks(autoHideNoticeTask);
            mainHandler.removeCallbacks(autoDimBubbleTask);
        }
        removeViewSafe(bubbleView, bubbleAdded);
        bubbleAdded = false;
        removeViewSafe(panelRoot, panelAdded);
        panelAdded = false;
        if (exec != null) {
            exec.shutdownNow();
        }
        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    private void loadLastAppliedPrefs() {
        SharedPreferences sp = getSharedPreferences(PREFS_NAME, MODE_PRIVATE);
        knownGamePid = sp.getInt("last_pid", -1);
        lastAppliedKind = sp.getString("last_kind", "");
        lastAppliedKey = sp.getString("last_key", "");
        lastAppliedLabel = sp.getString("last_label", "");
    }

    private void saveLastApplied(String kind, String key, String label) {
        lastAppliedKind = kind;
        lastAppliedKey = key;
        lastAppliedLabel = label;
        getSharedPreferences(PREFS_NAME, MODE_PRIVATE).edit()
            .putString("last_kind", kind)
            .putString("last_key", key)
            .putString("last_label", label)
            .apply();
    }

    private void trackGamePid(FnpClient.StateSnapshot snap) {
        if (!snap.gameOk || snap.pid <= 0) return;
        if (knownGamePid > 0 && snap.pid != knownGamePid && snap.activeCount == 0 && !lastAppliedKey.isEmpty()) {
            pidRestartBanner = true;
        } else if (snap.activeCount > 0) {
            pidRestartBanner = false;
        }
        if (snap.pid != knownGamePid) {
            knownGamePid = snap.pid;
            getSharedPreferences(PREFS_NAME, MODE_PRIVATE).edit()
                .putInt("last_pid", snap.pid)
                .apply();
        }
    }

    private void removeViewSafe(View v, boolean added) {
        if (added && v != null && wm != null) {
            try {
                wm.removeViewImmediate(v);
            } catch (Exception ignored) {
            }
        }
    }

    private void shutdownCompletely() {
        isRunning = false;
        if (mainHandler != null) {
            mainHandler.removeCallbacks(autoHideNoticeTask);
            mainHandler.removeCallbacks(autoDimBubbleTask);
        }
        removeViewSafe(bubbleView, bubbleAdded);
        bubbleAdded = false;
        removeViewSafe(panelRoot, panelAdded);
        panelAdded = false;
        stopForeground(true);
        stopSelf();
        // Exit cached Linux process cleanly so zero background process stays in /proc while playing
        if (mainHandler != null) {
            mainHandler.postDelayed(() -> Process.killProcess(Process.myPid()), 150);
        }
    }

    private void startForegroundNotification() {
        NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
        if (nm != null) {
            NotificationChannel ch = new NotificationChannel(
                CHANNEL_ID, "FNP Overlay", NotificationManager.IMPORTANCE_LOW);
            ch.setShowBadge(false);
            nm.createNotificationChannel(ch);
        }

        Intent openIntent = new Intent(this, OverlayService.class).setAction(ACTION_SHOW_PANEL);
        PendingIntent piOpen = PendingIntent.getService(
            this, 1, openIntent, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);

        Intent stopIntent = new Intent(this, OverlayService.class).setAction(ACTION_STOP);
        PendingIntent piStop = PendingIntent.getService(
            this, 2, stopIntent, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);

        Notification notif = new Notification.Builder(this, CHANNEL_ID)
            .setSmallIcon(R.drawable.ic_launcher)
            .setContentTitle("FNP Panel v4.6.2")
            .setContentText("Chạm mở bảng điều khiển hoặc thoát hẳn (giữ patch)")
            .setOngoing(true)
            .setContentIntent(piOpen)
            .addAction(new Notification.Action.Builder(null, "Mở bảng", piOpen).build())
            .addAction(new Notification.Action.Builder(null, "Thoát hẳn", piStop).build())
            .build();

        startForeground(NOTIF_ID, notif);
    }

    // ========================================================================
    // Smart Floating Bubble (Edge-Snap + Auto-Dim)
    // ========================================================================

    private void buildBubbleView() {
        DisplayMetrics dm = getResources().getDisplayMetrics();
        int size = UiHelper.dp(this, 46);
        bubbleLabel = new TextView(this);
        bubbleLabel.setText("FNP");
        bubbleLabel.setTextColor(UiHelper.C_CYAN);
        bubbleLabel.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        bubbleLabel.setTypeface(Typeface.DEFAULT_BOLD);
        bubbleLabel.setGravity(Gravity.CENTER);
        bubbleLabel.setBackground(UiHelper.circleStroke(this, Color.parseColor("#DD0F172A"), UiHelper.C_CYAN, 2));
        bubbleView = bubbleLabel;

        bubbleParams = new WindowManager.LayoutParams(
            size, size,
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
            PixelFormat.TRANSLUCENT);
        bubbleParams.gravity = Gravity.TOP | Gravity.START;
        // Default right-middle edge (avoids top-left lobby icons and bottom joystick)
        bubbleParams.x = Math.max(0, dm.widthPixels - size - UiHelper.dp(this, 6));
        bubbleParams.y = UiHelper.dp(this, 270);

        bubbleView.setOnTouchListener(new BubbleTouchListener(UiHelper.dp(this, 10)));
    }

    private void wakeBubbleAlpha() {
        if (bubbleView == null) return;
        bubbleView.setAlpha(1.0f);
        mainHandler.removeCallbacks(autoDimBubbleTask);
        if (bubbleAdded) {
            mainHandler.postDelayed(autoDimBubbleTask, 3000);
        }
    }

    private final class BubbleTouchListener implements View.OnTouchListener {
        private final int tapSlop;
        private int startX, startY;
        private float downRawX, downRawY;
        private boolean dragged;

        BubbleTouchListener(int tapSlop) {
            this.tapSlop = tapSlop;
        }

        @Override
        public boolean onTouch(View v, MotionEvent ev) {
            switch (ev.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    wakeBubbleAlpha();
                    startX = bubbleParams.x;
                    startY = bubbleParams.y;
                    downRawX = ev.getRawX();
                    downRawY = ev.getRawY();
                    dragged = false;
                    return true;
                case MotionEvent.ACTION_MOVE:
                    int dx = Math.round(ev.getRawX() - downRawX);
                    int dy = Math.round(ev.getRawY() - downRawY);
                    if (Math.abs(dx) > tapSlop || Math.abs(dy) > tapSlop) {
                        dragged = true;
                    }
                    if (dragged) {
                        DisplayMetrics dm = getResources().getDisplayMetrics();
                        bubbleParams.x = clamp(startX + dx, 0, Math.max(0, dm.widthPixels - bubbleParams.width));
                        bubbleParams.y = clamp(startY + dy, UiHelper.dp(OverlayService.this, 24),
                            Math.max(0, dm.heightPixels - bubbleParams.height - UiHelper.dp(OverlayService.this, 24)));
                        if (bubbleAdded) wm.updateViewLayout(bubbleView, bubbleParams);
                    }
                    return true;
                case MotionEvent.ACTION_UP:
                    if (!dragged) {
                        showPanel();
                    } else {
                        // Snap cleanly to nearest left/right screen edge
                        DisplayMetrics dm = getResources().getDisplayMetrics();
                        int pad = UiHelper.dp(OverlayService.this, 6);
                        int mid = dm.widthPixels / 2;
                        bubbleParams.x = (bubbleParams.x + bubbleParams.width / 2 < mid)
                            ? pad : Math.max(0, dm.widthPixels - bubbleParams.width - pad);
                        if (bubbleAdded) wm.updateViewLayout(bubbleView, bubbleParams);
                        wakeBubbleAlpha();
                    }
                    return true;
                default:
                    return false;
            }
        }
    }

    private void updateBubbleVisual() {
        if (bubbleLabel == null) return;
        int stroke;
        String txt;
        if (!state.rootOk || !state.gameOk) {
            stroke = UiHelper.C_RED;
            txt = "FNP";
        } else if (state.isToggleOn("stealth")) {
            stroke = UiHelper.C_GREEN;
            txt = state.activeCount > 0 ? String.valueOf(state.activeCount) : "28";
        } else if (state.gameplayCount > 0) {
            stroke = UiHelper.C_AMBER;
            txt = "!" + state.activeCount;
        } else {
            stroke = UiHelper.C_CYAN;
            txt = "FNP";
        }
        bubbleLabel.setText(txt);
        bubbleLabel.setTextColor(stroke);
        bubbleLabel.setBackground(UiHelper.circleStroke(this, Color.parseColor("#DD0F172A"), stroke, 2));
        wakeBubbleAlpha();
    }

    private void showBubble() {
        hideInlineInput();
        hideConfirmBar();
        if (panelAdded) {
            removeViewSafe(panelRoot, true);
            panelAdded = false;
        }
        if (!bubbleAdded) {
            try {
                wm.addView(bubbleView, bubbleParams);
                bubbleAdded = true;
            } catch (Exception ignored) {
            }
        }
        updateBubbleVisual();
    }

    // ========================================================================
    // Expanded Control Panel (2-row Fixed Tabs + Scroll Preservation)
    // ========================================================================

    private void buildPanelView() {
        DisplayMetrics dm = getResources().getDisplayMetrics();
        int panelW = Math.min(UiHelper.dp(this, 340), dm.widthPixels - UiHelper.dp(this, 14));
        int panelH = Math.min(UiHelper.dp(this, 520), dm.heightPixels - UiHelper.dp(this, 56));

        panelRoot = new LinearLayout(this);
        panelRoot.setOrientation(LinearLayout.VERTICAL);
        panelRoot.setBackground(UiHelper.roundedStroke(this, UiHelper.C_BG_PANEL, UiHelper.C_BORDER, 1, 14));

        // 1. Draggable header bar
        LinearLayout header = new LinearLayout(this);
        header.setOrientation(LinearLayout.HORIZONTAL);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setPadding(UiHelper.dp(this, 10), UiHelper.dp(this, 8), UiHelper.dp(this, 8), UiHelper.dp(this, 8));
        header.setBackground(UiHelper.rounded(this, UiHelper.C_BG_HEADER, 14));

        LinearLayout titleCol = new LinearLayout(this);
        titleCol.setOrientation(LinearLayout.VERTICAL);
        TextView titleTv = new TextView(this);
        titleTv.setText("FNP Panel v4.6.2");
        titleTv.setTextColor(UiHelper.C_CYAN);
        titleTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        titleTv.setTypeface(Typeface.DEFAULT_BOLD);
        titleCol.addView(titleTv);

        headerStatusTv = new TextView(this);
        headerStatusTv.setText("Đang kết nối...");
        headerStatusTv.setTextColor(UiHelper.C_TEXT_SUB);
        headerStatusTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        headerStatusTv.setSingleLine(true);
        headerStatusTv.setEllipsize(TextUtils.TruncateAt.END);
        titleCol.addView(headerStatusTv);

        header.addView(titleCol, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView btnSync = UiHelper.pillButton(this, "↻", UiHelper.C_BG_PILL, UiHelper.C_TEXT_MAIN, 9, 4, 13);
        btnSync.setOnClickListener(v -> refreshStateAsync("Đã đồng bộ lại từ RAM."));
        header.addView(btnSync, marginLp(4, 0, 0, 0));

        TextView btnMin = UiHelper.pillButton(this, "—", UiHelper.C_BG_PILL, UiHelper.C_TEXT_MAIN, 10, 4, 13);
        btnMin.setOnClickListener(v -> showBubble());
        header.addView(btnMin, marginLp(4, 0, 0, 0));

        TextView btnExit = UiHelper.pillButton(this, "✕", UiHelper.C_RED_DARK, UiHelper.C_TEXT_MAIN, 10, 4, 13);
        btnExit.setOnClickListener(v -> shutdownCompletely());
        header.addView(btnExit, marginLp(4, 0, 0, 0));

        header.setOnTouchListener(new PanelDragListener());
        panelRoot.addView(header, new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // 2. Smart notice banner (tap to dismiss, auto-hides green notices)
        noticeBarTv = new TextView(this);
        noticeBarTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        noticeBarTv.setTextColor(UiHelper.C_TEXT_MAIN);
        noticeBarTv.setPadding(UiHelper.dp(this, 10), UiHelper.dp(this, 5), UiHelper.dp(this, 10), UiHelper.dp(this, 5));
        noticeBarTv.setVisibility(View.GONE);
        noticeBarTv.setClickable(true);
        noticeBarTv.setOnClickListener(v -> clearNotice());
        panelRoot.addView(noticeBarTv, new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // 3. Inline confirm bar
        confirmBar = new LinearLayout(this);
        confirmBar.setOrientation(LinearLayout.VERTICAL);
        confirmBar.setBackgroundColor(UiHelper.C_AMBER_DARK);
        confirmBar.setPadding(UiHelper.dp(this, 10), UiHelper.dp(this, 7), UiHelper.dp(this, 10), UiHelper.dp(this, 7));
        confirmBar.setVisibility(View.GONE);

        confirmMsgTv = new TextView(this);
        confirmMsgTv.setTextColor(UiHelper.C_TEXT_MAIN);
        confirmMsgTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
        confirmBar.addView(confirmMsgTv);

        LinearLayout confirmBtns = new LinearLayout(this);
        confirmBtns.setOrientation(LinearLayout.HORIZONTAL);
        confirmBtns.setPadding(0, UiHelper.dp(this, 5), 0, 0);
        TextView btnYes = UiHelper.pillButton(this, "Xác nhận", UiHelper.C_RED, UiHelper.C_TEXT_MAIN, 12, 5, 11);
        btnYes.setOnClickListener(v -> {
            Runnable r = pendingConfirmAction;
            hideConfirmBar();
            if (r != null) r.run();
        });
        TextView btnNo = UiHelper.pillButton(this, "Hủy", UiHelper.C_BG_PILL, UiHelper.C_TEXT_MAIN, 12, 5, 11);
        btnNo.setOnClickListener(v -> hideConfirmBar());
        confirmBtns.addView(btnYes);
        confirmBtns.addView(btnNo, marginLp(8, 0, 0, 0));
        confirmBar.addView(confirmBtns);
        panelRoot.addView(confirmBar, new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // 4. Inline text input bar
        inputBar = new LinearLayout(this);
        inputBar.setOrientation(LinearLayout.VERTICAL);
        inputBar.setBackgroundColor(UiHelper.C_BG_HEADER);
        inputBar.setPadding(UiHelper.dp(this, 10), UiHelper.dp(this, 7), UiHelper.dp(this, 10), UiHelper.dp(this, 7));
        inputBar.setVisibility(View.GONE);

        inputPromptTv = new TextView(this);
        inputPromptTv.setTextColor(UiHelper.C_CYAN);
        inputPromptTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
        inputBar.addView(inputPromptTv);

        LinearLayout inputRow = new LinearLayout(this);
        inputRow.setOrientation(LinearLayout.HORIZONTAL);
        inputRow.setGravity(Gravity.CENTER_VERTICAL);
        inputRow.setPadding(0, UiHelper.dp(this, 4), 0, 0);

        inputEdit = new EditText(this);
        inputEdit.setSingleLine(true);
        inputEdit.setTextColor(UiHelper.C_TEXT_MAIN);
        inputEdit.setHintTextColor(UiHelper.C_TEXT_SUB);
        inputEdit.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        inputEdit.setPadding(UiHelper.dp(this, 8), UiHelper.dp(this, 5), UiHelper.dp(this, 8), UiHelper.dp(this, 5));
        inputEdit.setBackground(UiHelper.roundedStroke(this, UiHelper.C_BG_CARD, UiHelper.C_CYAN, 1, 6));
        inputRow.addView(inputEdit, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView btnSaveIn = UiHelper.pillButton(this, "Lưu", UiHelper.C_GREEN_DARK, UiHelper.C_TEXT_MAIN, 12, 6, 11.5f);
        btnSaveIn.setOnClickListener(v -> {
            String val = inputEdit.getText().toString().trim();
            InputSubmitCallback cb = pendingInputCallback;
            hideInlineInput();
            if (cb != null && !val.isEmpty()) cb.onSubmit(val);
        });
        TextView btnCancelIn = UiHelper.pillButton(this, "Hủy", UiHelper.C_BG_PILL, UiHelper.C_TEXT_MAIN, 10, 6, 11.5f);
        btnCancelIn.setOnClickListener(v -> hideInlineInput());
        inputRow.addView(btnSaveIn, marginLp(6, 0, 0, 0));
        inputRow.addView(btnCancelIn, marginLp(4, 0, 0, 0));
        inputBar.addView(inputRow);
        panelRoot.addView(inputBar, new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // 5. Fixed 2-row tab grid (all 7 tabs visible with zero horizontal scrolling!)
        tabGridHost = new LinearLayout(this);
        tabGridHost.setOrientation(LinearLayout.VERTICAL);
        tabGridHost.setPadding(UiHelper.dp(this, 8), UiHelper.dp(this, 6), UiHelper.dp(this, 8), UiHelper.dp(this, 4));
        panelRoot.addView(tabGridHost, new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // 6. Scrollable content host
        contentScroll = new ScrollView(this);
        contentHost = new LinearLayout(this);
        contentHost.setOrientation(LinearLayout.VERTICAL);
        contentHost.setPadding(UiHelper.dp(this, 8), UiHelper.dp(this, 4), UiHelper.dp(this, 8), UiHelper.dp(this, 10));
        contentScroll.addView(contentHost, new ViewGroup.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        panelRoot.addView(contentScroll, new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        panelParams = new WindowManager.LayoutParams(
            panelW, panelH,
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
            PixelFormat.TRANSLUCENT);
        panelParams.gravity = Gravity.TOP | Gravity.START;
        panelParams.x = Math.max(0, (dm.widthPixels - panelW) / 2);
        panelParams.y = UiHelper.dp(this, 42);
    }

    private final class PanelDragListener implements View.OnTouchListener {
        private int startX, startY;
        private float downRawX, downRawY;

        @Override
        public boolean onTouch(View v, MotionEvent ev) {
            switch (ev.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    startX = panelParams.x;
                    startY = panelParams.y;
                    downRawX = ev.getRawX();
                    downRawY = ev.getRawY();
                    return true;
                case MotionEvent.ACTION_MOVE:
                    DisplayMetrics dm = getResources().getDisplayMetrics();
                    panelParams.x = clamp(startX + Math.round(ev.getRawX() - downRawX),
                        0, Math.max(0, dm.widthPixels - panelParams.width));
                    panelParams.y = clamp(startY + Math.round(ev.getRawY() - downRawY),
                        UiHelper.dp(OverlayService.this, 20),
                        Math.max(0, dm.heightPixels - panelParams.height));
                    if (panelAdded) wm.updateViewLayout(panelRoot, panelParams);
                    return true;
                default:
                    return false;
            }
        }
    }

    private void showPanel() {
        mainHandler.removeCallbacks(autoDimBubbleTask);
        if (bubbleAdded) {
            removeViewSafe(bubbleView, true);
            bubbleAdded = false;
        }
        clampWindowPositions();
        if (!panelAdded) {
            try {
                wm.addView(panelRoot, panelParams);
                panelAdded = true;
            } catch (Exception ignored) {
            }
        }
        renderPanel(false);
        refreshStateAsync(null);
    }

    private void clampWindowPositions() {
        DisplayMetrics dm = getResources().getDisplayMetrics();
        if (bubbleParams != null) {
            bubbleParams.x = clamp(bubbleParams.x, 0, Math.max(0, dm.widthPixels - bubbleParams.width));
            bubbleParams.y = clamp(bubbleParams.y, UiHelper.dp(this, 24),
                Math.max(0, dm.heightPixels - bubbleParams.height - UiHelper.dp(this, 24)));
            if (bubbleAdded) wm.updateViewLayout(bubbleView, bubbleParams);
        }
        if (panelParams != null) {
            panelParams.width = Math.min(UiHelper.dp(this, 340), dm.widthPixels - UiHelper.dp(this, 14));
            panelParams.height = Math.min(UiHelper.dp(this, 520), dm.heightPixels - UiHelper.dp(this, 56));
            panelParams.x = clamp(panelParams.x, 0, Math.max(0, dm.widthPixels - panelParams.width));
            panelParams.y = clamp(panelParams.y, UiHelper.dp(this, 20),
                Math.max(0, dm.heightPixels - panelParams.height));
            if (panelAdded) wm.updateViewLayout(panelRoot, panelParams);
        }
    }

    private void setPanelFocusable(boolean focusable) {
        if (panelFocusable == focusable) return;
        panelFocusable = focusable;
        if (focusable) {
            panelParams.flags &= ~WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE;
            panelParams.softInputMode = WindowManager.LayoutParams.SOFT_INPUT_ADJUST_PAN;
        } else {
            panelParams.flags |= WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE;
        }
        if (panelAdded) {
            try {
                wm.updateViewLayout(panelRoot, panelParams);
            } catch (Exception ignored) {
            }
        }
    }

    private void clearNotice() {
        mainHandler.removeCallbacks(autoHideNoticeTask);
        if (noticeBarTv != null) noticeBarTv.setVisibility(View.GONE);
    }

    private void showNotice(String text, int bgColor, boolean autoFade) {
        mainHandler.removeCallbacks(autoHideNoticeTask);
        if (text == null || text.trim().isEmpty()) {
            noticeBarTv.setVisibility(View.GONE);
            return;
        }
        noticeBarTv.setText(text.trim());
        noticeBarTv.setBackgroundColor(bgColor);
        noticeBarTv.setVisibility(View.VISIBLE);
        if (autoFade) {
            mainHandler.postDelayed(autoHideNoticeTask, 3500);
        }
    }

    private void showConfirmBar(String msg, Runnable onConfirm) {
        hideInlineInput();
        pendingConfirmAction = onConfirm;
        confirmMsgTv.setText(msg);
        confirmBar.setVisibility(View.VISIBLE);
    }

    private void hideConfirmBar() {
        pendingConfirmAction = null;
        confirmBar.setVisibility(View.GONE);
    }

    private void showInlineInput(String prompt, String initialVal, InputSubmitCallback cb) {
        hideConfirmBar();
        pendingInputCallback = cb;
        inputPromptTv.setText(prompt);
        inputEdit.setText(initialVal != null ? initialVal : "");
        inputEdit.setSelection(inputEdit.getText().length());
        inputBar.setVisibility(View.VISIBLE);
        setPanelFocusable(true);
        inputEdit.requestFocus();
        mainHandler.postDelayed(() -> {
            InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
            if (imm != null) imm.showSoftInput(inputEdit, InputMethodManager.SHOW_IMPLICIT);
        }, 80);
    }

    private void hideInlineInput() {
        pendingInputCallback = null;
        if (inputBar != null) inputBar.setVisibility(View.GONE);
        InputMethodManager imm = (InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE);
        if (imm != null && inputEdit != null) {
            imm.hideSoftInputFromWindow(inputEdit.getWindowToken(), 0);
        }
        setPanelFocusable(false);
    }

    // ========================================================================
    // Single-su Async FNP Execution + Diagnostics Logging
    // ========================================================================

    private void refreshStateAsync(String okToast) {
        if (busy) return;
        busy = true;
        headerStatusTv.setText("Đang đồng bộ RAM...");
        exec.execute(() -> {
            FnpClient.ActionResult res = FnpClient.fetchStateTimed();
            FnpClient.StateSnapshot snap = res.state;
            diagLog.record("sync", res.exitCode, res.elapsedMs, snap.pid, snap.tracerPid,
                snap.gameOk ? ("active=" + snap.activeCount) : snap.error);
            mainHandler.post(() -> {
                busy = false;
                state = snap;
                trackGamePid(snap);
                if (!snap.rootOk) {
                    showNotice(snap.error, UiHelper.C_RED_DARK, false);
                } else if (!snap.gameOk) {
                    // Disconnected card inside tab already shows the message + Launch button
                    clearNotice();
                } else if (okToast != null) {
                    showNotice(okToast + " (" + res.elapsedMs + "ms)", UiHelper.C_GREEN_DARK, true);
                } else {
                    clearNotice();
                }
                updateBubbleVisual();
                if (panelAdded) renderPanel(true);
            });
        });
    }

    private void runFnpActionAsync(String logTag, String busyMsg, String... args) {
        if (busy) return;
        busy = true;
        hideConfirmBar();
        showNotice(busyMsg, UiHelper.C_CYAN_DARK, false);
        exec.execute(() -> {
            FnpClient.ActionResult res = FnpClient.runFnpWithState(args);
            FnpClient.StateSnapshot snap = res.state;
            diagLog.record(logTag, res.exitCode, res.elapsedMs, snap.pid, snap.tracerPid, res.message);
            mainHandler.post(() -> {
                busy = false;
                state = snap;
                trackGamePid(snap);
                if (res.exitCode == 0) {
                    showNotice(res.message + " (" + res.elapsedMs + "ms)", UiHelper.C_GREEN_DARK, true);
                } else {
                    showNotice(res.message, UiHelper.C_RED_DARK, false);
                }
                updateBubbleVisual();
                if (panelAdded) renderPanel(true);
            });
        });
    }

    private void runEnvHealthAndVerifyAsync() {
        if (busy) return;
        busy = true;
        showNotice("Đang kiểm tra 89 RVA + DenyList + HMA...", UiHelper.C_CYAN_DARK, false);
        exec.execute(() -> {
            FnpClient.EnvHealth eh = FnpClient.checkEnvAndVerify();
            String summary = "89RVA=" + (eh.verifyOk ? "OK" : "WARN")
                + " Deny=" + (eh.denyListOk ? "OK" : "NO")
                + " HMA=" + ((eh.hmaGameScopeOk && eh.hmaPanelHiddenOk) ? "OK" : "NO");
            diagLog.record("env+verify", eh.verifyOk ? 0 : 1, eh.elapsedMs,
                eh.state.pid, eh.state.tracerPid, summary);
            mainHandler.post(() -> {
                busy = false;
                envHealth = eh;
                state = eh.state;
                trackGamePid(eh.state);
                boolean allClean = eh.verifyOk && eh.denyListOk && eh.hmaGameScopeOk && eh.hmaPanelHiddenOk;
                showNotice(
                    (allClean ? "Toàn vẹn OK" : "Có mục cần kiểm tra") + " (" + eh.elapsedMs + "ms)",
                    allClean ? UiHelper.C_GREEN_DARK : UiHelper.C_AMBER_DARK,
                    true);
                updateBubbleVisual();
                if (panelAdded) renderPanel(true);
            });
        });
    }

    private void runLaunchGameAsync() {
        if (busy) return;
        busy = true;
        showNotice("Đang mở com.dxx.firenow (chờ 6 giây)...", UiHelper.C_CYAN_DARK, false);
        exec.execute(() -> {
            FnpClient.launchGame();
            try { Thread.sleep(6000); } catch (InterruptedException ignored) {}
            FnpClient.ActionResult res = FnpClient.fetchStateTimed();
            FnpClient.StateSnapshot snap = res.state;
            diagLog.record("launch", res.exitCode, res.elapsedMs, snap.pid, snap.tracerPid,
                snap.gameOk ? "connected" : snap.error);
            mainHandler.post(() -> {
                busy = false;
                state = snap;
                trackGamePid(snap);
                if (snap.gameOk) {
                    showNotice("Đã kết nối game PID " + snap.pid, UiHelper.C_GREEN_DARK, true);
                } else {
                    showNotice(snap.error, UiHelper.C_RED_DARK, false);
                }
                updateBubbleVisual();
                if (panelAdded) renderPanel(true);
            });
        });
    }

    private void runRestoreAndExitAsync() {
        if (busy) return;
        busy = true;
        showNotice("Đang khôi phục sạch 89 RVA trước khi thoát...", UiHelper.C_CYAN_DARK, false);
        exec.execute(() -> {
            FnpClient.ActionResult res = FnpClient.runFnpWithState("restore");
            diagLog.record("restore+exit", res.exitCode, res.elapsedMs,
                res.state.pid, res.state.tracerPid, res.message);
            mainHandler.post(() -> {
                busy = false;
                if (res.exitCode == 0) {
                    shutdownCompletely();
                } else {
                    state = res.state;
                    showNotice("Khôi phục lỗi: " + res.message, UiHelper.C_RED_DARK, false);
                    if (panelAdded) renderPanel(true);
                }
            });
        });
    }

    private void runExportLogAsync() {
        if (busy) return;
        busy = true;
        String srcPath = diagLog.getLogFilePath();
        exec.execute(() -> {
            FnpClient.ExecResult res = FnpClient.exportDiagLog(srcPath);
            mainHandler.post(() -> {
                busy = false;
                if (res.exitCode == 0) {
                    showNotice("Đã xuất log ra /data/adb/fnp/diag.log", UiHelper.C_GREEN_DARK, true);
                } else {
                    showNotice("Xuất log lỗi: " + res.bestMessage(), UiHelper.C_RED_DARK, false);
                }
            });
        });
    }

    // ========================================================================
    // Panel Rendering (Scroll-Preserving)
    // ========================================================================

    private void renderPanel(boolean preserveScroll) {
        final int savedScrollY = preserveScroll ? contentScroll.getScrollY() : 0;

        if (state.gameOk) {
            String tpStr = (state.tracerPid == 0) ? "TP=0" : ("TP=" + state.tracerPid + "!");
            headerStatusTv.setText("PID " + state.pid + " | " + tpStr + " | "
                + state.activeCount + "/34 | " + state.stealthShortTag());
            headerStatusTv.setTextColor(state.isToggleOn("stealth") ? UiHelper.C_GREEN
                : (state.gameplayCount > 0 ? UiHelper.C_AMBER : UiHelper.C_TEXT_SUB));
        } else {
            headerStatusTv.setText(state.rootOk ? "Chưa tìm thấy game đang chạy" : "Chưa có quyền Root");
            headerStatusTv.setTextColor(UiHelper.C_RED);
        }

        renderTwoRowTabs();
        contentHost.removeAllViews();

        if (!state.gameOk && activeTab != 6) {
            addDisconnectedCard();
        }

        if (activeTab == 0) {
            renderComboTab();
        } else if (activeTab >= 1 && activeTab <= PatchCatalog.GROUPS.length) {
            renderGroupTab(PatchCatalog.GROUPS[activeTab - 1]);
        } else {
            renderSystemTab();
        }

        contentScroll.post(() -> contentScroll.scrollTo(0, savedScrollY));
    }

    private void renderTwoRowTabs() {
        tabGridHost.removeAllViews();
        String[] labels = new String[7];
        labels[0] = "Combo";
        for (int i = 0; i < PatchCatalog.GROUPS.length; i++) {
            PatchCatalog.GroupDef g = PatchCatalog.GROUPS[i];
            int n = state.countGroupActive(g);
            labels[i + 1] = n > 0 ? (g.tabTitle + "(" + n + ")") : g.tabTitle;
        }
        labels[6] = "Hệ thống";

        // Row 1: indices 0, 1, 2, 3 (Combo, Ẩn, Chiến đấu, Vũ khí)
        LinearLayout row1 = makeTabRow(labels, 0, 4);
        // Row 2: indices 4, 5, 6 (Sinh tồn, Farm, Hệ thống)
        LinearLayout row2 = makeTabRow(labels, 4, 3);
        LinearLayout.LayoutParams r2lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        r2lp.topMargin = UiHelper.dp(this, 4);

        tabGridHost.addView(row1);
        tabGridHost.addView(row2, r2lp);
    }

    private LinearLayout makeTabRow(String[] labels, int startIdx, int count) {
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        for (int k = 0; k < count; k++) {
            final int idx = startIdx + k;
            boolean sel = (idx == activeTab);
            int bg = sel ? UiHelper.C_CYAN_DARK : UiHelper.C_BG_CARD;
            int fg = sel ? UiHelper.C_TEXT_MAIN : UiHelper.C_TEXT_SUB;
            TextView tv = UiHelper.pillButton(this, labels[idx], bg, fg, 4, 6, 11f);
            tv.setSingleLine(true);
            tv.setEllipsize(TextUtils.TruncateAt.END);
            tv.setOnClickListener(v -> {
                if (activeTab != idx) {
                    activeTab = idx;
                    renderPanel(false);
                }
            });
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
            if (k > 0) lp.leftMargin = UiHelper.dp(this, 4);
            row.addView(tv, lp);
        }
        return row;
    }

    private void addDisconnectedCard() {
        LinearLayout card = makeCard(UiHelper.C_RED_DARK, UiHelper.C_RED);
        TextView tv = new TextView(this);
        tv.setText(state.error.isEmpty() ? "Chưa kết nối được com.dxx.firenow." : state.error);
        tv.setTextColor(UiHelper.C_TEXT_MAIN);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
        card.addView(tv);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setPadding(0, UiHelper.dp(this, 6), 0, 0);
        TextView btnLaunch = UiHelper.pillButton(this, "Mở game", UiHelper.C_CYAN_DARK, UiHelper.C_TEXT_MAIN, 12, 6, 11.5f);
        btnLaunch.setOnClickListener(v -> runLaunchGameAsync());
        TextView btnRetry = UiHelper.pillButton(this, "Thử kết nối lại", UiHelper.C_BG_PILL, UiHelper.C_TEXT_MAIN, 12, 6, 11.5f);
        btnRetry.setOnClickListener(v -> refreshStateAsync("Đã kết nối lại."));
        row.addView(btnLaunch);
        row.addView(btnRetry, marginLp(8, 0, 0, 0));
        card.addView(row);
        contentHost.addView(card, cardLp());
    }

    private void renderComboTab() {
        // 1. New game session (PID changed) quick re-apply card
        if (pidRestartBanner && state.gameOk && !lastAppliedKey.isEmpty()) {
            LinearLayout card = makeCard(UiHelper.C_BG_CARD_ON, UiHelper.C_CYAN);
            LinearLayout row = new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);
            TextView tv = new TextView(this);
            tv.setText("Phiên game mới (PID " + state.pid + "). Áp lại nhanh:");
            tv.setTextColor(UiHelper.C_TEXT_MAIN);
            tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
            row.addView(tv, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

            TextView btnReapply = UiHelper.pillButton(this, lastAppliedLabel,
                UiHelper.C_CYAN_DARK, UiHelper.C_TEXT_MAIN, 10, 6, 11);
            btnReapply.setOnClickListener(v -> {
                pidRestartBanner = false;
                if ("preset".equals(lastAppliedKind)) {
                    runFnpActionAsync("preset:" + lastAppliedKey, "Áp lại " + lastAppliedLabel + "...",
                        "preset", lastAppliedKey);
                } else {
                    runFnpActionAsync("combo:" + lastAppliedKey, "Áp lại " + lastAppliedLabel + "...",
                        "combo", "apply", lastAppliedKey);
                }
            });
            row.addView(btnReapply, marginLp(6, 0, 0, 0));
            card.addView(row);
            contentHost.addView(card, cardLp());
        }

        // 2. Quick-action 2-button bar (Off Gameplay keeping Stealth | Restore All)
        if (state.gameOk && state.activeCount > 0) {
            LinearLayout qRow = new LinearLayout(this);
            qRow.setOrientation(LinearLayout.HORIZONTAL);
            TextView bOffGp = UiHelper.pillButton(this,
                "Tắt Gameplay giữ Ẩn (" + state.gameplayCount + ")",
                UiHelper.C_AMBER_DARK, UiHelper.C_TEXT_MAIN, 8, 7, 11);
            bOffGp.setOnClickListener(v -> runFnpActionAsync("off-gameplay", "Đang tắt gameplay...", "off-gameplay"));

            TextView bRestore = UiHelper.pillButton(this, "Khôi phục gốc",
                UiHelper.C_RED_DARK, UiHelper.C_TEXT_MAIN, 10, 7, 11);
            bRestore.setOnClickListener(v -> showConfirmBar("Khôi phục sạch toàn bộ 89 RVA về gốc?",
                () -> runFnpActionAsync("restore", "Đang khôi phục 89 RVA...", "restore")));

            LinearLayout.LayoutParams lp1 = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.3f);
            LinearLayout.LayoutParams lp2 = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 0.9f);
            lp2.leftMargin = UiHelper.dp(this, 6);
            qRow.addView(bOffGp, lp1);
            qRow.addView(bRestore, lp2);
            contentHost.addView(qRow, cardLp());
        }

        addSectionTitle("Combo mẫu (tự bật Ẩn trước khi bật gameplay)");
        for (PatchCatalog.PresetInfo p : PatchCatalog.PRESETS) {
            boolean active = state.isPresetActive(p.key);
            LinearLayout card = makeCard(active ? UiHelper.C_BG_CARD_ON : UiHelper.C_BG_CARD,
                active ? UiHelper.C_GREEN : UiHelper.C_BORDER);
            LinearLayout row = new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);

            LinearLayout col = new LinearLayout(this);
            col.setOrientation(LinearLayout.VERTICAL);
            TextView t1 = new TextView(this);
            t1.setText((active ? "[Đang dùng] " : "") + p.title);
            t1.setTextColor(active ? UiHelper.C_GREEN : UiHelper.C_TEXT_MAIN);
            t1.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
            t1.setTypeface(Typeface.DEFAULT_BOLD);
            col.addView(t1);

            TextView t2 = new TextView(this);
            t2.setText(p.subtitle);
            t2.setTextColor(UiHelper.C_TEXT_SUB);
            t2.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
            col.addView(t2);

            row.addView(col, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

            TextView btn = UiHelper.pillButton(this, active ? "Áp lại" : "Bật",
                active ? UiHelper.C_GREEN_DARK : UiHelper.C_CYAN_DARK, UiHelper.C_TEXT_MAIN, 12, 6, 11.5f);
            btn.setOnClickListener(v -> {
                saveLastApplied("preset", p.key, p.title);
                runFnpActionAsync("preset:" + p.key, "Đang áp dụng " + p.title + "...", "preset", p.key);
            });
            row.addView(btn, marginLp(8, 0, 0, 0));

            card.addView(row);
            contentHost.addView(card, cardLp());
        }

        // Save current state as custom combo (guarded against 0 active items)
        addSectionTitle("Combo cá nhân (" + state.combos.size() + " đã lưu)");
        TextView btnSaveNew = UiHelper.pillButton(this,
            "+ Lưu trạng thái hiện tại thành Combo (" + state.activeCount + " mục)",
            UiHelper.C_BG_PILL, state.activeCount > 0 ? UiHelper.C_CYAN : UiHelper.C_TEXT_SUB, 12, 8, 12);
        btnSaveNew.setOnClickListener(v -> {
            if (state.activeCount <= 0) {
                showNotice("Chưa bật tính năng nào để lưu thành Combo.", UiHelper.C_AMBER_DARK, true);
                return;
            }
            String defName = "Combo " + (state.combos.size() + 1);
            showInlineInput("Nhập tên combo muốn lưu:", defName, name ->
                runFnpActionAsync("combo-save:" + name, "Đang lưu combo '" + name + "'...", "combo", "save", name));
        });
        contentHost.addView(btnSaveNew, cardLp());

        for (FnpClient.SavedComboInfo c : state.combos) {
            LinearLayout card = makeCard(c.active ? UiHelper.C_BG_CARD_ON : UiHelper.C_BG_CARD,
                c.active ? UiHelper.C_GREEN : UiHelper.C_BORDER);
            TextView title = new TextView(this);
            title.setText((c.active ? "[Đang dùng] " : "") + c.name + " (" + c.itemCount + " mục)");
            title.setTextColor(c.active ? UiHelper.C_GREEN : UiHelper.C_TEXT_MAIN);
            title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
            title.setTypeface(Typeface.DEFAULT_BOLD);
            card.addView(title);

            LinearLayout btns = new LinearLayout(this);
            btns.setOrientation(LinearLayout.HORIZONTAL);
            btns.setPadding(0, UiHelper.dp(this, 6), 0, 0);

            TextView bApply = UiHelper.pillButton(this, "Áp dụng", UiHelper.C_CYAN_DARK, UiHelper.C_TEXT_MAIN, 10, 5, 11);
            bApply.setOnClickListener(v -> {
                saveLastApplied("combo", c.name, c.name);
                runFnpActionAsync("combo:" + c.name, "Áp combo '" + c.name + "'...", "combo", "apply", c.name);
            });

            TextView bOver = UiHelper.pillButton(this, "Ghi đè", UiHelper.C_BG_PILL, UiHelper.C_TEXT_MAIN, 9, 5, 11);
            bOver.setOnClickListener(v -> {
                if (state.activeCount <= 0) {
                    showNotice("Không ghi đè combo bằng trạng thái 0 mục.", UiHelper.C_AMBER_DARK, true);
                    return;
                }
                runFnpActionAsync("combo-save:" + c.name, "Ghi đè combo '" + c.name + "'...", "combo", "save", c.name);
            });

            TextView bRen = UiHelper.pillButton(this, "Đổi tên", UiHelper.C_BG_PILL, UiHelper.C_TEXT_MAIN, 9, 5, 11);
            bRen.setOnClickListener(v -> showInlineInput("Đổi tên '" + c.name + "' thành:", c.name, newName ->
                runFnpActionAsync("combo-ren", "Đổi tên combo...", "combo", "rename", c.name, newName)));

            TextView bDel = UiHelper.pillButton(this, "Xóa", UiHelper.C_RED_DARK, UiHelper.C_TEXT_MAIN, 9, 5, 11);
            bDel.setOnClickListener(v -> showConfirmBar("Xóa combo \"" + c.name + "\"?", () ->
                runFnpActionAsync("combo-del:" + c.name, "Đang xóa combo...", "combo", "delete", c.name)));

            btns.addView(bApply);
            btns.addView(bOver, marginLp(5, 0, 0, 0));
            btns.addView(bRen, marginLp(5, 0, 0, 0));
            btns.addView(bDel, marginLp(5, 0, 0, 0));
            card.addView(btns);
            contentHost.addView(card, cardLp());
        }
    }

    private void renderGroupTab(PatchCatalog.GroupDef g) {
        int active = state.countGroupActive(g);
        LinearLayout topRow = new LinearLayout(this);
        topRow.setOrientation(LinearLayout.HORIZONTAL);
        topRow.setGravity(Gravity.CENTER_VERTICAL);
        topRow.setPadding(UiHelper.dp(this, 2), UiHelper.dp(this, 2), UiHelper.dp(this, 2), UiHelper.dp(this, 6));

        TextView hdr = new TextView(this);
        hdr.setText(g.fullTitle + " (" + active + "/" + g.items.length + ")");
        hdr.setTextColor(UiHelper.C_TEXT_SUB);
        hdr.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
        hdr.setTypeface(Typeface.DEFAULT_BOLD);
        topRow.addView(hdr, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        if (active > 0) {
            TextView btnOff = UiHelper.pillButton(this, "Tắt nhóm (" + active + ")",
                UiHelper.C_RED_DARK, UiHelper.C_TEXT_MAIN, 10, 4, 11);
            btnOff.setOnClickListener(v -> {
                if (g.isStealth && state.gameplayCount > 0) {
                    showConfirmBar("Vẫn còn " + state.gameplayCount + " mục gameplay đang BẬT. Chắc chắn muốn tắt toàn bộ nhóm Ẩn?",
                        () -> runFnpActionAsync("off-group:stealth", "Đang tắt nhóm Ẩn...", "--force", "off-group", g.id));
                } else {
                    runFnpActionAsync("off-group:" + g.id, "Đang tắt nhóm " + g.tabTitle + "...", "off-group", g.id);
                }
            });
            topRow.addView(btnOff);
        }
        contentHost.addView(topRow);

        for (PatchCatalog.GroupItem it : g.items) {
            if (!it.isTier) {
                PatchCatalog.ToggleDef td = PatchCatalog.findToggle(it.key);
                if (td != null) addToggleCard(td);
            } else {
                PatchCatalog.TierDef rd = PatchCatalog.findTier(it.key);
                if (rd != null) addTierCard(rd);
            }
        }
    }

    private void addToggleCard(PatchCatalog.ToggleDef td) {
        boolean on = state.isToggleOn(td.key);
        LinearLayout card = makeCard(on ? UiHelper.C_BG_CARD_ON : UiHelper.C_BG_CARD,
            on ? UiHelper.C_GREEN : UiHelper.C_BORDER);
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);

        TextView lbl = new TextView(this);
        lbl.setText(td.title);
        lbl.setTextColor(on ? UiHelper.C_TEXT_MAIN : Color.parseColor("#CBD5E1"));
        lbl.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        row.addView(lbl, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        TextView sw = UiHelper.pillButton(this, on ? "BẬT" : "TẮT",
            on ? UiHelper.C_GREEN_DARK : UiHelper.C_BG_PILL,
            on ? UiHelper.C_TEXT_MAIN : UiHelper.C_TEXT_SUB, 12, 6, 11);
        View.OnClickListener click = v -> {
            if (on) {
                if ("stealth".equals(td.key) && state.gameplayCount > 0) {
                    showConfirmBar("Vẫn còn " + state.gameplayCount + " mục gameplay đang BẬT. Chắc chắn tắt Ẩn 28 lõi?",
                        () -> runFnpActionAsync("off:stealth", "Đang tắt Ẩn 28 lõi...", "--force", "off", "stealth"));
                } else {
                    runFnpActionAsync("off:" + td.key, "Đang tắt " + td.key + "...", "off", td.key);
                }
            } else {
                runFnpActionAsync("on:" + td.key, "Đang bật " + td.key + "...", "on", td.key);
            }
        };
        sw.setOnClickListener(click);
        card.setOnClickListener(click);

        row.addView(sw, marginLp(8, 0, 0, 0));
        card.addView(row);
        contentHost.addView(card, cardLp());
    }

    private void addTierCard(PatchCatalog.TierDef rd) {
        int curLvl = state.getTierLevel(rd.key);
        boolean active = curLvl > 1;
        LinearLayout card = makeCard(active ? UiHelper.C_BG_CARD_ON : UiHelper.C_BG_CARD,
            active ? UiHelper.C_CYAN : UiHelper.C_BORDER);

        TextView lbl = new TextView(this);
        lbl.setText(rd.title);
        lbl.setTextColor(active ? UiHelper.C_TEXT_MAIN : Color.parseColor("#CBD5E1"));
        lbl.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        if (active) lbl.setTypeface(Typeface.DEFAULT_BOLD);
        card.addView(lbl);

        HorizontalScrollView hsv = new HorizontalScrollView(this);
        hsv.setHorizontalScrollBarEnabled(false);
        hsv.setPadding(0, UiHelper.dp(this, 6), 0, 0);
        LinearLayout pills = new LinearLayout(this);
        pills.setOrientation(LinearLayout.HORIZONTAL);

        for (int i = 0; i < rd.displayLevels.length; i++) {
            PatchCatalog.TierLevelDef lv = rd.displayLevels[i];
            boolean sel = (lv.levelIndex == curLvl);
            int bg = sel ? (lv.levelIndex == 1 ? UiHelper.C_BORDER : UiHelper.C_CYAN_DARK) : UiHelper.C_BG_PILL;
            int fg = sel ? UiHelper.C_TEXT_MAIN : UiHelper.C_TEXT_SUB;
            TextView pill = UiHelper.pillButton(this, lv.badge, bg, fg, 10, 5, 11);
            pill.setOnClickListener(v -> {
                if (lv.levelIndex == curLvl) return;
                runFnpActionAsync("tier:" + rd.key + "=" + lv.cliArg,
                    "Chuyển " + rd.key + " -> " + lv.badge + "...", "tier", rd.key, lv.cliArg);
            });
            pills.addView(pill, marginLp(i == 0 ? 0 : 5, 0, 0, 0));
        }

        hsv.addView(pills);
        card.addView(hsv);
        contentHost.addView(card, cardLp());
    }

    private void renderSystemTab() {
        // 1. Live info card
        LinearLayout infoCard = makeCard(UiHelper.C_BG_CARD, UiHelper.C_BORDER);
        TextView infoTv = new TextView(this);
        if (state.gameOk) {
            infoTv.setText(
                "Target: com.dxx.firenow v5.4.1 (1670)\n"
                + "PID: " + state.pid + " | TracerPid: " + state.tracerPid
                + (state.tracerPid == 0 ? " (SẠCH)" : " (CẢNH BÁO)") + "\n"
                + "libil2cpp: " + state.base + "\n"
                + "Đang bật: " + state.activeCount + "/34 (Gameplay: " + state.gameplayCount + ") | " + state.stealthShortTag()
            );
        } else {
            infoTv.setText("Trạng thái: Chưa kết nối game.\n" + state.error);
        }
        infoTv.setTextColor(UiHelper.C_TEXT_MAIN);
        infoTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
        infoCard.addView(infoTv);
        contentHost.addView(infoCard, cardLp());

        // 2. Anti-ban & integrity check button + live badges
        addFullButton("Kiểm tra toàn diện (Verify 89 RVA + DenyList + HMA)",
            UiHelper.C_CYAN_DARK, v -> runEnvHealthAndVerifyAsync());

        if (envHealth.checked) {
            LinearLayout hCard = makeCard(UiHelper.C_BG_CARD, UiHelper.C_CYAN);
            LinearLayout badgeRow = new LinearLayout(this);
            badgeRow.setOrientation(LinearLayout.HORIZONTAL);
            addHealthBadge(badgeRow, "TP=0", state.gameOk && state.tracerPid == 0, false);
            addHealthBadge(badgeRow, "DenyList", envHealth.denyListOk, true);
            addHealthBadge(badgeRow, "HMA Game", envHealth.hmaGameScopeOk, true);
            addHealthBadge(badgeRow, "HMA Panel", envHealth.hmaPanelHiddenOk, true);
            hCard.addView(badgeRow);

            if (!envHealth.hmaGameScopeOk || !envHealth.hmaPanelHiddenOk) {
                TextView hint = new TextView(this);
                hint.setText("Gợi ý: Mở HMA -> Cài đặt -> Nhập /sdcard/Download/hma_config.json để ẩn FNP Panel khỏi game.");
                hint.setTextColor(UiHelper.C_AMBER);
                hint.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
                hint.setPadding(0, UiHelper.dp(this, 6), 0, 0);
                hCard.addView(hint);
            }

            if (!envHealth.verifyText.isEmpty()) {
                TextView vTv = new TextView(this);
                vTv.setText(envHealth.verifyText);
                vTv.setTextColor(UiHelper.C_TEXT_MAIN);
                vTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
                vTv.setTypeface(Typeface.MONOSPACE);
                vTv.setPadding(0, UiHelper.dp(this, 6), 0, 0);
                hCard.addView(vTv);
            }
            contentHost.addView(hCard, cardLp());
        }

        if (!state.gameOk) {
            addFullButton("Mở game com.dxx.firenow", UiHelper.C_BG_PILL, v -> runLaunchGameAsync());
        }

        addFullButton("Tắt hết Gameplay — Giữ nguyên Ẩn dấu vết (" + state.gameplayCount + " mục)",
            UiHelper.C_AMBER_DARK, v -> runFnpActionAsync("off-gameplay", "Đang tắt hết gameplay...", "off-gameplay"));

        addFullButton("Khôi phục toàn bộ 89 RVA về gốc (Gameplay → Stealth)",
            UiHelper.C_RED_DARK, v -> showConfirmBar("Khôi phục sạch toàn bộ 89 RVA về mặc định?",
                () -> runFnpActionAsync("restore", "Đang khôi phục toàn bộ 89 RVA...", "restore")));

        addFullButton("Thoát hẳn Overlay (GIỮ patch đang bật — 0 chạy nền)",
            UiHelper.C_GREEN_DARK, v -> shutdownCompletely());

        addFullButton("Khôi phục sạch về gốc & Thoát hẳn Overlay",
            UiHelper.C_RED, v -> showConfirmBar("Khôi phục toàn bộ 89 RVA về gốc rồi đóng hẳn FNP Panel?",
                this::runRestoreAndExitAsync));

        // 3. Active feature list
        if (state.activeCount > 0) {
            addSectionTitle("Danh sách đang bật (" + state.activeCount + " mục)");
            LinearLayout listCard = makeCard(UiHelper.C_BG_CARD, UiHelper.C_BORDER);
            StringBuilder sb = new StringBuilder();
            for (PatchCatalog.GroupDef g : PatchCatalog.GROUPS) {
                for (PatchCatalog.GroupItem it : g.items) {
                    if (!it.isTier && state.isToggleOn(it.key)) {
                        PatchCatalog.ToggleDef td = PatchCatalog.findToggle(it.key);
                        if (td != null) sb.append("• ").append(td.title).append('\n');
                    } else if (it.isTier && state.getTierLevel(it.key) > 1) {
                        PatchCatalog.TierDef rd = PatchCatalog.findTier(it.key);
                        int lv = state.getTierLevel(it.key);
                        if (rd != null) {
                            String badge = String.valueOf(lv);
                            for (PatchCatalog.TierLevelDef d : rd.displayLevels) {
                                if (d.levelIndex == lv) { badge = d.badge; break; }
                            }
                            sb.append("• ").append(rd.title).append(": ").append(badge).append('\n');
                        }
                    }
                }
            }
            TextView tv = new TextView(this);
            tv.setText(sb.toString().trim());
            tv.setTextColor(UiHelper.C_TEXT_SUB);
            tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
            listCard.addView(tv);
            contentHost.addView(listCard, cardLp());
        }

        // 4. Diagnostics operation log viewer
        addSectionTitle("Log thao tác & Độ trễ (" + diagLog.count() + " gần nhất)");
        LinearLayout logCard = makeCard(UiHelper.C_BG_CARD, UiHelper.C_BORDER);
        List<String> recent = diagLog.getRecent(12);
        TextView logTv = new TextView(this);
        if (recent.isEmpty()) {
            logTv.setText("Chưa có log thao tác nào.");
        } else {
            StringBuilder sb = new StringBuilder();
            for (int i = 0; i < recent.size(); i++) {
                if (i > 0) sb.append('\n');
                sb.append(recent.get(i));
            }
            logTv.setText(sb.toString());
        }
        logTv.setTextColor(UiHelper.C_TEXT_SUB);
        logTv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.5f);
        logTv.setTypeface(Typeface.MONOSPACE);
        logCard.addView(logTv);

        LinearLayout logBtns = new LinearLayout(this);
        logBtns.setOrientation(LinearLayout.HORIZONTAL);
        logBtns.setPadding(0, UiHelper.dp(this, 6), 0, 0);
        TextView bExport = UiHelper.pillButton(this, "Xuất /data/adb/fnp/diag.log",
            UiHelper.C_BG_PILL, UiHelper.C_CYAN, 10, 5, 10.5f);
        bExport.setOnClickListener(v -> runExportLogAsync());
        TextView bClear = UiHelper.pillButton(this, "Xóa log",
            UiHelper.C_RED_DARK, UiHelper.C_TEXT_MAIN, 10, 5, 10.5f);
        bClear.setOnClickListener(v -> {
            diagLog.clear();
            renderPanel(true);
        });
        logBtns.addView(bExport);
        logBtns.addView(bClear, marginLp(6, 0, 0, 0));
        logCard.addView(logBtns);
        contentHost.addView(logCard, cardLp());
    }

    private void addHealthBadge(LinearLayout row, String label, boolean ok, boolean addLeftMargin) {
        TextView tv = UiHelper.pillButton(this,
            label + (ok ? " ✓" : " ✗"),
            ok ? UiHelper.C_GREEN_DARK : UiHelper.C_RED_DARK,
            UiHelper.C_TEXT_MAIN, 4, 5, 10f);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        if (addLeftMargin) lp.leftMargin = UiHelper.dp(this, 4);
        row.addView(tv, lp);
    }

    private void addSectionTitle(String text) {
        TextView tv = new TextView(this);
        tv.setText(text);
        tv.setTextColor(UiHelper.C_TEXT_SUB);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        tv.setTypeface(Typeface.DEFAULT_BOLD);
        tv.setPadding(UiHelper.dp(this, 2), UiHelper.dp(this, 6), UiHelper.dp(this, 2), UiHelper.dp(this, 4));
        contentHost.addView(tv);
    }

    private void addFullButton(String text, int bgColor, View.OnClickListener listener) {
        TextView btn = UiHelper.pillButton(this, text, bgColor, UiHelper.C_TEXT_MAIN, 12, 9, 11.5f);
        btn.setOnClickListener(listener);
        contentHost.addView(btn, cardLp());
    }

    private LinearLayout makeCard(int bgColor, int strokeColor) {
        LinearLayout ll = new LinearLayout(this);
        ll.setOrientation(LinearLayout.VERTICAL);
        ll.setPadding(UiHelper.dp(this, 10), UiHelper.dp(this, 8), UiHelper.dp(this, 10), UiHelper.dp(this, 8));
        ll.setBackground(UiHelper.roundedStroke(this, bgColor, strokeColor, 1, 10));
        return ll;
    }

    private LinearLayout.LayoutParams cardLp() {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = UiHelper.dp(this, 6);
        return lp;
    }

    private LinearLayout.LayoutParams marginLp(int lDp, int tDp, int rDp, int bDp) {
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.setMargins(UiHelper.dp(this, lDp), UiHelper.dp(this, tDp),
            UiHelper.dp(this, rDp), UiHelper.dp(this, bDp));
        return lp;
    }

    private static int clamp(int v, int lo, int hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }
}
