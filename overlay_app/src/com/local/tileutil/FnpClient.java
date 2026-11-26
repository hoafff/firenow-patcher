package com.local.tileutil;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.TimeUnit;

public final class FnpClient {

    public static final String FNP_BIN = "/data/adb/fnp/fnp";

    public static final class ExecResult {
        public final int exitCode;
        public final String stdout;
        public final String stderr;

        public ExecResult(int exitCode, String stdout, String stderr) {
            this.exitCode = exitCode;
            this.stdout = stdout;
            this.stderr = stderr;
        }

        public String bestMessage() {
            String err = stderr.trim();
            if (!err.isEmpty()) return err;
            String out = stdout.trim();
            if (!out.isEmpty()) return out;
            return "Mã thoát " + exitCode;
        }
    }

    public static final class SavedComboInfo {
        public final String name;
        public final int itemCount;
        public final boolean active;

        public SavedComboInfo(String name, int itemCount, boolean active) {
            this.name = name;
            this.itemCount = itemCount;
            this.active = active;
        }
    }

    public static final class StateSnapshot {
        public boolean rootOk = true;
        public boolean gameOk = false;
        public String error = "";
        public int pid = -1;
        public int tracerPid = -1;
        public String base = "";
        public int activeCount = 0;
        public int gameplayCount = 0;
        public final Map<String, Boolean> presets = new HashMap<>();
        public final Map<String, Boolean> toggles = new HashMap<>();
        public final Map<String, Integer> tiers = new HashMap<>();
        public final List<SavedComboInfo> combos = new ArrayList<>();

        public boolean isToggleOn(String key) {
            Boolean v = toggles.get(key);
            return v != null && v;
        }

        public int getTierLevel(String key) {
            Integer v = tiers.get(key);
            return v != null ? v : 1;
        }

        public boolean isPresetActive(String key) {
            Boolean v = presets.get(key);
            return v != null && v;
        }

        public int countGroupActive(PatchCatalog.GroupDef g) {
            int n = 0;
            for (PatchCatalog.GroupItem it : g.items) {
                if (it.isTier) {
                    if (getTierLevel(it.key) > 1) n++;
                } else {
                    if (isToggleOn(it.key)) n++;
                }
            }
            return n;
        }

        public String stealthShortTag() {
            boolean s0 = isToggleOn("stealth");
            boolean s1 = isToggleOn("stealthDeep");
            boolean s2 = isToggleOn("stealthEscape");
            if (!s0 && !s1 && !s2) return "Ẩn:TẮT";
            StringBuilder sb = new StringBuilder();
            if (s0) sb.append("28");
            if (s1) sb.append("+4");
            if (s2) sb.append("+EC");
            if (!s0) return "Ẩn:LẺ(" + sb + ")";
            return "Ẩn:" + sb + (s2 ? "" : "đ");
        }
    }

    private static String shQuote(String s) {
        if (s == null) return "''";
        return "'" + s.replace("'", "'\\''") + "'";
    }

    private static String readAllFiltered(InputStream is, boolean filterLinkerWarn) {
        StringBuilder sb = new StringBuilder();
        try (BufferedReader br = new BufferedReader(new InputStreamReader(is, StandardCharsets.UTF_8))) {
            String line;
            while ((line = br.readLine()) != null) {
                if (filterLinkerWarn && line.contains("WARNING: linker:")) continue;
                if (sb.length() > 0) sb.append('\n');
                sb.append(line);
            }
        } catch (Exception ignored) {
        }
        return sb.toString();
    }

    public static ExecResult runRootShell(String cmd, int timeoutSec) {
        Process proc = null;
        try {
            ProcessBuilder pb = new ProcessBuilder("su", "-c", cmd);
            proc = pb.start();
            final Process p = proc;
            final String[] outHolder = new String[] { "" };
            final String[] errHolder = new String[] { "" };

            Thread tOut = new Thread(() -> outHolder[0] = readAllFiltered(p.getInputStream(), true));
            Thread tErr = new Thread(() -> errHolder[0] = readAllFiltered(p.getErrorStream(), true));
            tOut.start();
            tErr.start();

            boolean done = p.waitFor(timeoutSec, TimeUnit.SECONDS);
            if (!done) {
                p.destroyForcibly();
                tOut.join(500);
                tErr.join(500);
                return new ExecResult(-1, outHolder[0], "Hết thời gian chờ quyền root (timeout).");
            }
            tOut.join(1000);
            tErr.join(1000);
            return new ExecResult(p.exitValue(), outHolder[0], errHolder[0]);
        } catch (Exception e) {
            if (proc != null) proc.destroyForcibly();
            return new ExecResult(-1, "", "Lỗi gọi su: " + e.getMessage());
        }
    }

    public static ExecResult runFnp(int timeoutSec, String... args) {
        StringBuilder cmd = new StringBuilder(FNP_BIN);
        for (String a : args) {
            cmd.append(' ').append(shQuote(a));
        }
        return runRootShell(cmd.toString(), timeoutSec);
    }

    public static ExecResult runFnp(String... args) {
        return runFnp(8, args);
    }

    public static ExecResult checkRootAndBinary() {
        return runRootShell("test -x " + FNP_BIN + " && " + FNP_BIN + " help >/dev/null && echo OK_ROOT", 20);
    }

    public static ExecResult launchGame() {
        return runRootShell("am start -n com.dxx.firenow/com.unity3d.player.UnityPlayerActivityOverride", 8);
    }

    public static StateSnapshot fetchState() {
        StateSnapshot st = new StateSnapshot();
        ExecResult res = runFnp(8, "state-kv");
        if (res.exitCode != 0) {
            st.rootOk = false;
            st.gameOk = false;
            String msg = res.bestMessage();
            if (msg.isEmpty() || res.exitCode == 13 || res.exitCode == 255) {
                st.error = "Chưa có quyền Root (hãy mở Magisk -> Siêu người dùng bật FNP Panel).";
            } else {
                st.error = "Lỗi root/fnp (rc=" + res.exitCode + "): " + msg;
            }
            return st;
        }

        boolean sawOkKey = false;
        String[] lines = res.stdout.split("\n");
        for (String raw : lines) {
            int eq = raw.indexOf('=');
            if (eq <= 0) continue;
            String k = raw.substring(0, eq).trim();
            String v = raw.substring(eq + 1).trim();
            if ("ok".equals(k)) {
                sawOkKey = true;
                st.gameOk = "1".equals(v);
            } else if ("err".equals(k)) {
                st.error = v;
            } else if ("pid".equals(k)) {
                st.pid = parseIntSafe(v, -1);
            } else if ("tracer".equals(k)) {
                st.tracerPid = parseIntSafe(v, -1);
            } else if ("base".equals(k)) {
                st.base = v;
            } else if ("active".equals(k)) {
                st.activeCount = parseIntSafe(v, 0);
            } else if ("gameplay".equals(k)) {
                st.gameplayCount = parseIntSafe(v, 0);
            } else if (k.startsWith("p.")) {
                st.presets.put(k.substring(2), "1".equals(v));
            } else if (k.startsWith("t.")) {
                st.toggles.put(k.substring(2), "1".equals(v));
            } else if (k.startsWith("r.")) {
                st.tiers.put(k.substring(2), parseIntSafe(v, 1));
            } else if (k.startsWith("c.")) {
                // format: name|count|active (name may not contain | in practice; parse from right)
                int lastBar = v.lastIndexOf('|');
                if (lastBar > 0) {
                    int prevBar = v.lastIndexOf('|', lastBar - 1);
                    if (prevBar > 0) {
                        String cname = v.substring(0, prevBar);
                        int cnt = parseIntSafe(v.substring(prevBar + 1, lastBar), 0);
                        boolean act = "1".equals(v.substring(lastBar + 1));
                        st.combos.add(new SavedComboInfo(cname, cnt, act));
                    }
                }
            }
        }

        if (!sawOkKey) {
            st.rootOk = false;
            st.gameOk = false;
            st.error = "Không nhận được dữ liệu từ " + FNP_BIN + " (kiểm tra quyền Root trong Magisk).";
        }
        return st;
    }

    private static int parseIntSafe(String s, int def) {
        try {
            return Integer.parseInt(s);
        } catch (Exception e) {
            return def;
        }
    }
}
