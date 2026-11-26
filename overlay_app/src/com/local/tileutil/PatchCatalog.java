package com.local.tileutil;

public final class PatchCatalog {

    public static final class ToggleDef {
        public final String key;
        public final String title;
        public final boolean isStealth;

        public ToggleDef(String key, String title, boolean isStealth) {
            this.key = key;
            this.title = title;
            this.isStealth = isStealth;
        }
    }

    public static final class TierLevelDef {
        public final int levelIndex;   // 1-based matching fnp state-kv r.<key>
        public final String badge;     // compact button text
        public final String cliArg;    // exact CLI arg for `fnp tier <key> <cliArg>`

        public TierLevelDef(int levelIndex, String badge, String cliArg) {
            this.levelIndex = levelIndex;
            this.badge = badge;
            this.cliArg = cliArg;
        }
    }

    public static final class TierDef {
        public final String key;
        public final String title;
        public final TierLevelDef[] displayLevels; // ordered for UI buttons

        public TierDef(String key, String title, TierLevelDef... displayLevels) {
            this.key = key;
            this.title = title;
            this.displayLevels = displayLevels;
        }
    }

    public static final class GroupItem {
        public final boolean isTier;
        public final String key;

        private GroupItem(boolean isTier, String key) {
            this.isTier = isTier;
            this.key = key;
        }

        public static GroupItem toggle(String key) { return new GroupItem(false, key); }
        public static GroupItem tier(String key)   { return new GroupItem(true, key); }
    }

    public static final class GroupDef {
        public final String id;
        public final String tabTitle;
        public final String fullTitle;
        public final boolean isStealth;
        public final GroupItem[] items;

        public GroupDef(String id, String tabTitle, String fullTitle, boolean isStealth, GroupItem... items) {
            this.id = id;
            this.tabTitle = tabTitle;
            this.fullTitle = fullTitle;
            this.isStealth = isStealth;
            this.items = items;
        }
    }

    public static final class PresetInfo {
        public final String key;
        public final String title;
        public final String subtitle;

        public PresetInfo(String key, String title, String subtitle) {
            this.key = key;
            this.title = title;
            this.subtitle = subtitle;
        }
    }

    public static final PresetInfo[] PRESETS = new PresetInfo[] {
        new PresetInfo("safe",  "PvE An Toàn",   "Ẩn 28 lõi | ATK gốc | Bất tử + Crit | Hồi chiêu 0.25s | Rương 3 KN"),
        new PresetInfo("fast",  "Leo Ải Nhanh",  "Ẩn 28 lõi | 1M ATK | Rương 5 KN | +2 sao | Xóa khiên quái"),
        new PresetInfo("clear", "Xả Toàn Màn",   "Ẩn 28+4 | 1M ATK | Rương 5 KN | Max 5 sao | To/Tồn tại 4x | CD 0.125s"),
    };

    public static final ToggleDef[] TOGGLES = new ToggleDef[] {
        new ToggleDef("stealth",       "Ẩn dấu vết & Chặn kiểm tra (28 lõi)", true),
        new ToggleDef("stealthDeep",   "Chặn ghi log bắn/trúng đạn (4 điểm sâu)", true),
        new ToggleDef("stealthEscape", "Chặn kiểm tra chế độ Escape (BossDur=0)", true),
        new ToggleDef("def",           "Bất tử / Miễn sát thương (Bật ăn ngay)", false),
        new ToggleDef("antiDebuff",    "Miễn hiệu ứng xấu (độc, làm chậm...)", false),
        new ToggleDef("crit",          "Chí mạng 100% (Roll lại X2)", false),
        new ToggleDef("superCrit",     "Siêu chí mạng 100%", false),
        new ToggleDef("bossDmg",       "Sát thương Boss & Tinh anh (32x)", false),
        new ToggleDef("secKill",       "Kết liễu ngay khi trúng đòn (100%)", false),
        new ToggleDef("noEnemyShield", "Xóa khiên quái thường (Khiên = 0)", false),
        new ToggleDef("magnet",        "Hút EXP & đồ phạm vi lớn (31m)", false),
        new ToggleDef("exp",           "Lên cấp tức thì (1 viên EXP = 1 cấp)", false),
        new ToggleDef("freeRefresh",   "Làm mới chọn kỹ năng vô hạn (ẩn đếm)", false),
        new ToggleDef("smallHitbox",   "Thu nhỏ vùng trúng đạn Hero (0.25m)", false),
        new ToggleDef("freezeEnemy",   "Đóng băng quái thường (Boss vẫn đi)", false),
        new ToggleDef("fastPetRescue", "Cứu Pet bị hạ siêu nhanh (~0.16s)", false),
        new ToggleDef("aoePierce",     "Chiêu AoE/Mono xuyên 31 mục tiêu", false),
        new ToggleDef("bulletPierce",  "Đạn xuyên 31 mục tiêu (Drone/Bom/SR)", false),
        new ToggleDef("skipAd",        "Bỏ qua quảng cáo (nhận thưởng ngay)", false),
    };

    public static final TierDef[] TIERS = new TierDef[] {
        new TierDef("atk", "Lực đánh / Sát thương gốc (ATK)",
            new TierLevelDef(1, "Gốc",   "off"),
            new TierLevelDef(2, "100K",  "100k"),
            new TierLevelDef(5, "300K",  "300k"),
            new TierLevelDef(3, "1M",    "1m"),
            new TierLevelDef(4, "16.7M", "16.7m")
        ),
        new TierDef("critDmg", "Hệ số sát thương chí mạng",
            new TierLevelDef(1, "Gốc", "off"),
            new TierLevelDef(2, "4x",  "4x"),
            new TierLevelDef(3, "16x", "16x"),
            new TierLevelDef(4, "31x", "31x")
        ),
        new TierDef("cd", "Hồi chiêu vũ khí (bắn liên tục)",
            new TierLevelDef(1, "Gốc",    "off"),
            new TierLevelDef(2, "0.25s",  "0.25"),
            new TierLevelDef(3, "0.125s", "0.125")
        ),
        new TierDef("skillCd", "Hồi chiêu kỹ năng chủ động",
            new TierLevelDef(1, "Gốc",   "off"),
            new TierLevelDef(2, "1.0s",  "1.0"),
            new TierLevelDef(3, "0.5s",  "0.5"),
            new TierLevelDef(4, "0.25s", "0.25")
        ),
        new TierDef("move", "Tốc độ chạy (Hero + Pet)",
            new TierLevelDef(1, "Gốc",  "off"),
            new TierLevelDef(2, "12.0", "12"),
            new TierLevelDef(3, "16.0", "16"),
            new TierLevelDef(4, "24.0", "24")
        ),
        new TierDef("hpRegen", "Hồi máu tự động nhanh",
            new TierLevelDef(1, "Gốc",     "off"),
            new TierLevelDef(2, "16%/1s",  "16"),
            new TierLevelDef(3, "31%/0.5s","31")
        ),
        new TierDef("bossChest", "Rương Boss nhiều kỹ năng (3 / 5)",
            new TierLevelDef(1, "Gốc",  "off"),
            new TierLevelDef(2, "3 KN", "3kn"),
            new TierLevelDef(3, "5 KN", "5kn")
        ),
        new TierDef("skillMultiLvl", "Tăng nhiều sao mỗi lần chọn KN",
            new TierLevelDef(1, "+1s",    "off"),
            new TierLevelDef(2, "+2s",    "+2"),
            new TierLevelDef(3, "+3s",    "+3"),
            new TierLevelDef(4, "Max 5s", "max")
        ),
        new TierDef("expRate", "Nhân lượng EXP nhặt được",
            new TierLevelDef(1, "1x",  "off"),
            new TierLevelDef(2, "2x",  "2x"),
            new TierLevelDef(3, "4x",  "4x"),
            new TierLevelDef(4, "8x",  "8x"),
            new TierLevelDef(5, "16x", "16x")
        ),
        new TierDef("goldRate", "Nhân Vàng rơi trong trận",
            new TierLevelDef(1, "1x",  "off"),
            new TierLevelDef(2, "2x",  "2x"),
            new TierLevelDef(3, "4x",  "4x"),
            new TierLevelDef(4, "8x",  "8x"),
            new TierLevelDef(5, "16x", "16x")
        ),
        new TierDef("shape", "Phóng to phạm vi chiêu thức",
            new TierLevelDef(1, "Gốc", "off"),
            new TierLevelDef(2, "2x",  "2x"),
            new TierLevelDef(3, "4x",  "4x"),
            new TierLevelDef(4, "8x",  "8x")
        ),
        new TierDef("life", "Tăng thời gian tồn tại đạn/chiêu",
            new TierLevelDef(1, "Gốc", "off"),
            new TierLevelDef(2, "2x",  "2x"),
            new TierLevelDef(3, "4x",  "4x"),
            new TierLevelDef(4, "8x",  "8x")
        ),
        new TierDef("bspeed", "Tốc độ đạn bay",
            new TierLevelDef(1, "Gốc",      "off"),
            new TierLevelDef(2, "2x Cơ bản","2x"),
            new TierLevelDef(3, "4x Cơ bản","4x"),
            new TierLevelDef(4, "2x Full",  "2xfull"),
            new TierLevelDef(5, "4x Full",  "4xfull")
        ),
        new TierDef("aoeShape", "Vòng AoE to hơn (Tỏi / Từ trường)",
            new TierLevelDef(1, "Gốc", "off"),
            new TierLevelDef(2, "2x",  "2x"),
            new TierLevelDef(3, "4x",  "4x")
        ),
        new TierDef("aoeTick", "Vòng AoE gây sát thương nhanh hơn",
            new TierLevelDef(1, "1x", "off"),
            new TierLevelDef(2, "4x", "4x"),
            new TierLevelDef(3, "8x", "8x")
        ),
    };

    public static final GroupDef[] GROUPS = new GroupDef[] {
        new GroupDef("stealth", "Ẩn", "Bảo vệ & Ẩn dấu vết", true,
            GroupItem.toggle("stealth"),
            GroupItem.toggle("stealthDeep"),
            GroupItem.toggle("stealthEscape")
        ),
        new GroupDef("combat", "Chiến đấu", "Sát thương & Chiến đấu", false,
            GroupItem.tier("atk"),
            GroupItem.toggle("crit"),
            GroupItem.tier("critDmg"),
            GroupItem.toggle("superCrit"),
            GroupItem.toggle("bossDmg"),
            GroupItem.toggle("secKill"),
            GroupItem.toggle("noEnemyShield")
        ),
        new GroupDef("weapon", "Vũ khí", "Vũ khí, Chiêu & AoE", false,
            GroupItem.tier("cd"),
            GroupItem.tier("skillCd"),
            GroupItem.tier("shape"),
            GroupItem.tier("life"),
            GroupItem.tier("bspeed"),
            GroupItem.toggle("bulletPierce"),
            GroupItem.tier("aoeShape"),
            GroupItem.tier("aoeTick"),
            GroupItem.toggle("aoePierce")
        ),
        new GroupDef("survival", "Sinh tồn", "Sinh tồn, Quái & Pet", false,
            GroupItem.toggle("def"),
            GroupItem.tier("hpRegen"),
            GroupItem.toggle("antiDebuff"),
            GroupItem.toggle("smallHitbox"),
            GroupItem.tier("move"),
            GroupItem.toggle("freezeEnemy"),
            GroupItem.toggle("fastPetRescue")
        ),
        new GroupDef("farm", "Farm", "Farm, Rương & Tiện ích", false,
            GroupItem.tier("bossChest"),
            GroupItem.tier("skillMultiLvl"),
            GroupItem.toggle("exp"),
            GroupItem.tier("expRate"),
            GroupItem.tier("goldRate"),
            GroupItem.toggle("magnet"),
            GroupItem.toggle("freeRefresh"),
            GroupItem.toggle("skipAd")
        ),
    };

    public static ToggleDef findToggle(String key) {
        for (ToggleDef t : TOGGLES) {
            if (t.key.equals(key)) return t;
        }
        return null;
    }

    public static TierDef findTier(String key) {
        for (TierDef t : TIERS) {
            if (t.key.equals(key)) return t;
        }
        return null;
    }
}
