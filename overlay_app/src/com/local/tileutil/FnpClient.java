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
    private static final String KV_MARKER = "---FNP_KV---";
    private static final String ENV_DENY_MARKER = "---ENV_DENY---";
    private static final String ENV_HMA_MARKER = "---ENV_HMA---";
    private static final String ENV_VERIFY_MARKER = "---ENV_VERIFY---";

    public static final class ExecResult {
        public final int exitCode;
        public final String stdout;
        public final String stderr;
        public final long elapsedMs;

        public ExecResult(int exitCode, String stdout, String stderr, long elapsedMs) {
            this.exitCode = exitCode;
            this.stdout = stdout;
            this.stderr = stderr;
            this.elapsedMs = elapsedMs;
        }

        public String bestMessage() {
            String err = stderr.trim();
            if (!err.isEmpty()) return err;
            String out = stdout.trim();
            if (!out.isEmpty()) return out;
            return "Mã thoát " + exitCode;
        }
    }

    public static final class ActionResult {
        public final int exitCode;
        public final String message;
        public final String rawActionOutput;
        public final long elapsedMs;
        public final StateSnapshot state;

        public ActionResult(int exitCode, String message, String rawActionOutput,
                            long elapsedMs, StateSnapshot state) {
            this.exitCode = exitCode;
            this.message = message;
            this.rawActionOutput = rawActionOutput;
            this.elapsedMs = elapsedMs;
            this.state = state;
        }
    }

    public static final class EnvHealth {
        public boolean checked = false;
        public boolean denyListOk = false;
        public boolean hmaFound = false;
        public boolean hmaGameScopeOk = false;
        public boolean hmaPanelHiddenOk = false;
        public boolean verifyOk = false;
        public String verifyText = "";
        public long elapsedMs = 0;
        public StateSnapshot state = new StateSnapshot();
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
        long t0 = System.nanoTime();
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
            long ms = (System.nanoTime() - t0) / 1_000_000L;
            if (!done) {
                p.destroyForcibly();
                tOut.join(500);
                tErr.join(500);
                return new ExecResult(-1, outHolder[0], "Hết thời gian chờ quyền root (timeout).", ms);
            }
            tOut.join(1000);
            tErr.join(1000);
            return new ExecResult(p.exitValue(), outHolder[0], errHolder[0], ms);
        } catch (Exception e) {
            if (proc != null) proc.destroyForcibly();
            long ms = (System.nanoTime() - t0) / 1_000_000L;
            return new ExecResult(-1, "", "Lỗi gọi su: " + e.getMessage(), ms);
        }
    }

    public static ExecResult runFnp(int timeoutSec, String... args) {
        StringBuilder cmd = new StringBuilder(FNP_BIN);
        for (String a : args) {
            cmd.append(' ').append(shQuote(a));
        }
        return runRootShell(cmd.toString(), timeoutSec);
    }

    public static ExecResult checkRootAndBinary() {
        return runRootShell("test -x " + FNP_BIN + " && " + FNP_BIN + " help >/dev/null && echo OK_ROOT", 20);
    }

    public static ExecResult launchGame() {
        return runRootShell("am start -n com.dxx.firenow/com.unity3d.player.UnityPlayerActivityOverride", 8);
    }

    public static ExecResult exportDiagLog(String appLogPath) {
        String cmd = "cp " + shQuote(appLogPath) + " /data/adb/fnp/diag.log && chmod 600 /data/adb/fnp/diag.log && echo OK";
        return runRootShell(cmd, 8);
    }

    // Single `su` call: runs `/data/adb/fnp/fnp --kv <args...>` and parses both action output & fresh state!
    public static ActionResult runFnpWithState(String... args) {
        String[] fullArgs = new String[args.length + 1];
        fullArgs[0] = "--kv";
        System.arraycopy(args, 0, fullArgs, 1, args.length);
        ExecResult res = runFnp(10, fullArgs);

        String actionOut = res.stdout;
        String kvBlock = null;
        int idx = res.stdout.indexOf(KV_MARKER);
        if (idx >= 0) {
            actionOut = res.stdout.substring(0, idx).trim();
            kvBlock = res.stdout.substring(idx + KV_MARKER.length()).trim();
        }

        StateSnapshot snap;
        if (kvBlock != null) {
            snap = parseKvBlock(kvBlock);
        } else {
            snap = new StateSnapshot();
            snap.rootOk = false;
            snap.gameOk = false;
            String msg = res.bestMessage();
            if (msg.isEmpty() || res.exitCode == 13 || res.exitCode == 255) {
                snap.error = "Chưa có quyền Root (mở Magisk -> Siêu người dùng bật FNP Panel).";
            } else {
                snap.error = "Lỗi root/fnp (rc=" + res.exitCode + "): " + msg;
            }
        }

        String msg;
        if (res.exitCode == 0) {
            msg = actionOut.isEmpty() ? "Hoàn tất." : compactTwoLines(actionOut);
        } else {
            String err = res.stderr.trim();
            msg = !err.isEmpty() ? compactTwoLines(err)
                : (!actionOut.isEmpty() ? compactTwoLines(actionOut) : snap.error);
        }
        return new ActionResult(res.exitCode, msg, actionOut, res.elapsedMs, snap);
    }

    public static ActionResult fetchStateTimed() {
        ExecResult res = runFnp(8, "state-kv");
        if (res.exitCode != 0) {
            StateSnapshot st = new StateSnapshot();
            st.rootOk = false;
            st.gameOk = false;
            String msg = res.bestMessage();
            if (msg.isEmpty() || res.exitCode == 13 || res.exitCode == 255) {
                st.error = "Chưa có quyền Root (mở Magisk -> Siêu người dùng bật FNP Panel).";
            } else {
                st.error = "Lỗi root/fnp (rc=" + res.exitCode + "): " + msg;
            }
            return new ActionResult(res.exitCode, st.error, "", res.elapsedMs, st);
        }
        StateSnapshot st = parseKvBlock(res.stdout);
        return new ActionResult(st.gameOk ? 0 : 1, st.gameOk ? "Đã đồng bộ RAM." : st.error,
            "", res.elapsedMs, st);
    }

    // Single `su` call checking Magisk DenyList + HMA config + fnp --kv verify!
    public static EnvHealth checkEnvAndVerify() {
        EnvHealth eh = new EnvHealth();
        String cmd =
            "echo " + ENV_DENY_MARKER + "; "
            + "magisk --denylist ls 2>/dev/null; "
            + "echo " + ENV_HMA_MARKER + "; "
            + "cat /data/misc/hide_my_applist_*/config.json 2>/dev/null; "
            + "echo ''; echo " + ENV_VERIFY_MARKER + "; "
            + FNP_BIN + " --kv verify; "
            + "echo \"VERIFY_RC=$?\"";

        ExecResult res = runRootShell(cmd, 10);
        eh.elapsedMs = res.elapsedMs;
        String out = res.stdout;

        String denyPart = extractBetween(out, ENV_DENY_MARKER, ENV_HMA_MARKER);
        String hmaPart = extractBetween(out, ENV_HMA_MARKER, ENV_VERIFY_MARKER);
        String verifyAndKv = extractAfter(out, ENV_VERIFY_MARKER);

        eh.denyListOk = denyPart.contains("com.dxx.firenow");

        String hmaTrim = hmaPart.trim();
        if (!hmaTrim.isEmpty()) {
            eh.hmaFound = true;
            // Check scope contains "com.dxx.firenow" after "scope"
            int scopeIdx = hmaTrim.indexOf("\"scope\"");
            if (scopeIdx >= 0) {
                eh.hmaGameScopeOk = hmaTrim.indexOf("\"com.dxx.firenow\"", scopeIdx) >= 0;
            }
            // Check HideModTools / templates contains "com.local.tileutil"
            int tplIdx = hmaTrim.indexOf("\"templates\"");
            int tplEnd = (scopeIdx > tplIdx && tplIdx >= 0) ? scopeIdx : hmaTrim.length();
            if (tplIdx >= 0) {
                String tplSection = hmaTrim.substring(tplIdx, tplEnd);
                eh.hmaPanelHiddenOk = tplSection.contains("\"com.local.tileutil\"");
            }
        }

        int kvIdx = verifyAndKv.indexOf(KV_MARKER);
        String verifyTxt = (kvIdx >= 0) ? verifyAndKv.substring(0, kvIdx).trim() : verifyAndKv.trim();
        String kvSection = (kvIdx >= 0) ? verifyAndKv.substring(kvIdx + KV_MARKER.length()).trim() : "";

        // Parse VERIFY_RC=0 from end of kvSection
        int vrc = 1;
        StringBuilder cleanKv = new StringBuilder();
        for (String line : kvSection.split("\n")) {
            if (line.startsWith("VERIFY_RC=")) {
                vrc = parseIntSafe(line.substring("VERIFY_RC=".length()).trim(), 1);
            } else {
                if (cleanKv.length() > 0) cleanKv.append('\n');
                cleanKv.append(line);
            }
        }

        eh.verifyOk = (vrc == 0);
        eh.verifyText = verifyTxt.isEmpty() ? res.bestMessage() : verifyTxt;
        if (cleanKv.length() > 0) {
            eh.state = parseKvBlock(cleanKv.toString());
        } else {
            eh.state.rootOk = false;
            eh.state.error = res.bestMessage();
        }
        eh.checked = true;
        return eh;
    }

    private static StateSnapshot parseKvBlock(String text) {
        StateSnapshot st = new StateSnapshot();
        boolean sawOkKey = false;
        String[] lines = text.split("\n");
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

    private static String extractBetween(String src, String startMarker, String endMarker) {
        int s = src.indexOf(startMarker);
        if (s < 0) return "";
        s += startMarker.length();
        int e = src.indexOf(endMarker, s);
        return (e < 0) ? src.substring(s) : src.substring(s, e);
    }

    private static String extractAfter(String src, String marker) {
        int s = src.indexOf(marker);
        return (s < 0) ? "" : src.substring(s + marker.length());
    }

    private static String compactTwoLines(String s) {
        int nl = s.indexOf('\n');
        if (nl > 0) {
            int nl2 = s.indexOf('\n', nl + 1);
            if (nl2 > 0) return s.substring(0, nl2);
        }
        return s;
    }

    private static int parseIntSafe(String s, int def) {
        try {
            return Integer.parseInt(s);
        } catch (Exception e) {
            return def;
        }
    }
}
