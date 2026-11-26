package com.local.tileutil;

import android.content.Context;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import java.util.Locale;

public final class DiagLogger {

    private static final int MAX_ENTRIES = 40;
    private static final long MAX_FILE_BYTES = 64 * 1024;
    private static final String LOG_FILENAME = "diag.log";

    private final File logFile;
    private final List<String> entries = new ArrayList<>();
    private final SimpleDateFormat fmt = new SimpleDateFormat("HH:mm:ss", Locale.US);

    public DiagLogger(Context ctx) {
        this.logFile = new File(ctx.getFilesDir(), LOG_FILENAME);
        loadExisting();
    }

    public synchronized void record(String action, int rc, long elapsedMs,
                                    int pid, int tracerPid, String detail) {
        String ts = fmt.format(new Date());
        String shortDetail = detail != null ? detail.replace('\n', ' ').trim() : "";
        if (shortDetail.length() > 90) {
            shortDetail = shortDetail.substring(0, 90) + "...";
        }
        String line = "[" + ts + "] " + action
            + " | " + (rc == 0 ? "OK" : ("ERR(" + rc + ")"))
            + " " + elapsedMs + "ms"
            + (pid > 0 ? (" PID=" + pid + " TP=" + tracerPid) : "")
            + (shortDetail.isEmpty() ? "" : (" | " + shortDetail));

        entries.add(0, line);
        while (entries.size() > MAX_ENTRIES) {
            entries.remove(entries.size() - 1);
        }
        appendToFile(line);
    }

    public synchronized List<String> getRecent(int limit) {
        int n = Math.min(limit, entries.size());
        return new ArrayList<>(entries.subList(0, n));
    }

    public synchronized int count() {
        return entries.size();
    }

    public synchronized void clear() {
        entries.clear();
        if (logFile.exists()) {
            //noinspection ResultOfMethodCallIgnored
            logFile.delete();
        }
    }

    public synchronized String getLogFilePath() {
        return logFile.getAbsolutePath();
    }

    private void loadExisting() {
        if (!logFile.exists()) return;
        List<String> lines = new ArrayList<>();
        try (BufferedReader br = new BufferedReader(
                new InputStreamReader(new FileInputStream(logFile), StandardCharsets.UTF_8))) {
            String l;
            while ((l = br.readLine()) != null) {
                if (!l.trim().isEmpty()) lines.add(l);
            }
        } catch (Exception ignored) {
        }
        for (int i = lines.size() - 1; i >= 0 && entries.size() < MAX_ENTRIES; i--) {
            entries.add(lines.get(i));
        }
    }

    private void appendToFile(String line) {
        try {
            if (logFile.exists() && logFile.length() > MAX_FILE_BYTES) {
                // Keep only the latest entries on disk
                StringBuilder sb = new StringBuilder();
                for (int i = entries.size() - 1; i >= 0; i--) {
                    sb.append(entries.get(i)).append('\n');
                }
                try (FileOutputStream fos = new FileOutputStream(logFile, false)) {
                    fos.write(sb.toString().getBytes(StandardCharsets.UTF_8));
                }
                return;
            }
            try (FileOutputStream fos = new FileOutputStream(logFile, true)) {
                fos.write((line + "\n").getBytes(StandardCharsets.UTF_8));
            }
        } catch (Exception ignored) {
        }
    }
}
