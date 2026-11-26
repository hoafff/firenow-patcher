-- ver4.6.1.lua | Menu Hỗ Trợ Tổng Hợp v4.6.1 (ARM64 - Survivor.io v5.4.1 / versionCode 1670)
-- Target: libil2cpp.so (build v5.4.1 / 1670, .text VA = 0x05AC8000)
-- Upgrades from v4.6:
--   - Gỡ bỏ battleSpeed (0x074D2308 chuyển sang LEGACY_ORIG để restoreAll() vẫn dọn sạch nếu chạy đè từ v4.6)
--   - Sửa restoreAll(): không báo thành công giả hay xóa cache byte gốc khi không tìm thấy libil2cpp.so; mục Thoát kiểm tra kết quả trước khi đóng
--   - Sửa applyPreset(): cảnh báo xác nhận nếu combo cá nhân có bật gameplay nhưng tắt/không bật Ẩn dấu vết (28đ lõi)
--   - Sửa menuRamScan(): nhãn & prompt chế độ Xor hỗ trợ cú pháp biểu thức GG (text) thay vì gắn nhầm Obscured
--   - Hoàn thiện: writeTargetsBatch() kiểm tra gg.isProcessPaused() trước khi pause/resume; ưu tiên STATIC_ORIG/LEGACY_ORIG; rollback savedCombos nếu ghi file lỗi
--   - 7 tính năng trong trận thêm từ nhánh v4.6 (tổng 34 tính năng trên bố cục menu 9 dòng, tự nạp combo từ v4.6/v4.5/v4.4/v4.3/v4.2):
--       + Rương Boss luôn ra 3 hoặc 5 kỹ năng (bossChest: SurvivorInGame.GetLotteryEventData+0x1FC 0x07493D9C)
--       + Tăng nhiều cấp mỗi lần chọn kỹ năng (+2 / +3 / Max 5 sao: skillMultiLvl 0x073DECCC)
--       + Miễn toàn bộ hiệu ứng xấu (antiDebuff: CPlayerDebuffManager.ApplyDebuff 0x0740631C)
--       + Hồi máu tự động nhanh 16%/1s hoặc 31%/0.5s (hpRegen: CombatComponentLifecycle.OnUpdate 0x073F3734 + 0x073F3780)
--       + Xóa khiên quái (noEnemyShield: StatsGroup.ToEntityStats+0xD4 0x0752548C -> 0.0f)
--       + Đóng băng di chuyển quái ECS Follow + Straight (freezeEnemy: 0x066AD760 + 0x066AE898 -> dt=0.0f)
--       + Cứu Pet ngã siêu nhanh 32x (fastPetRescue: StatsGroup.GetRescueTimeRateReduce 0x07524508 -> 0.96875f)

local TARGET_BUILD          = "v5.4.1 (1670)"
local EXPECTED_VERSION_CODE = 1670
local LIB_IL2CPP            = "libil2cpp.so"
local INS_RET               = 0xD65F03C0
local INS_NOP               = 0xD503201F
local FREEZE_TAG            = "[v461]"

-- libil2cpp.so (v5.4.1 / 1670): segment .text (Xa) page-aligned VA = 0x05AC8000 (file VA = 0x05AC8D54)
local IL2CPP_TEXT_VA = 0x05AC8000

-- Neo chữ ký kép cố định (không bị patch, đều nằm trên trang plaintext)
-- Neo 1: Survivor.BattlePlayerInfo.get_Def1 + set_Def1 (0x072E5130..0x072E513C)
local IL2CPP_SIG1_RVA = 0x072E5130
local IL2CPP_SIG1_DWS = { 0xBD410800, 0xD65F03C0, 0xBD010800, 0xD65F03C0 }
-- Neo 2: Survivor.Game.StatsGroup.GetBulletShapeRadius (0x075243E0..0x075243E4)
local IL2CPP_SIG2_RVA = 0x075243E0
local IL2CPP_SIG2_DWS = { 0x52800561, 0x17FFFF6F }

local CACHE_PATH       = (gg.EXT_CACHE_DIR or gg.EXT_FILES_DIR or "/sdcard") .. "/ver461_orig_1670.lua"
local COMBO_PATH       = (gg.EXT_FILES_DIR or gg.EXT_CACHE_DIR or "/sdcard") .. "/ver461_combos.lua"
local OLD_COMBO_PATHS  = {
  (gg.EXT_FILES_DIR or gg.EXT_CACHE_DIR or "/sdcard") .. "/ver46_combos.lua",
  (gg.EXT_FILES_DIR or gg.EXT_CACHE_DIR or "/sdcard") .. "/ver45_combos.lua",
  (gg.EXT_FILES_DIR or gg.EXT_CACHE_DIR or "/sdcard") .. "/ver44_combos.lua",
  (gg.EXT_FILES_DIR or gg.EXT_CACHE_DIR or "/sdcard") .. "/ver43_combos.lua",
  (gg.EXT_FILES_DIR or gg.EXT_CACHE_DIR or "/sdcard") .. "/ver42_combos.lua",
}

-- Byte gốc runtime (đã giải mã trang XOR 0x9D) xác minh từ libil2cpp.so build v5.4.1 (1670)
local STATIC_ORIG = {
  [0x06364028] = { 0xF81E0FFE, 0xA9014FF4 },
  [0x0636D594] = { 0xF81E0FFE },
  [0x0636D5FC] = { 0xF81E0FFE },
  [0x0636DE98] = { 0xA9BE57FE },
  [0x0636E7E8] = { 0xA9BE57FE },
  [0x0636E98C] = { 0xF81C0FFE },
  [0x0636EB64] = { 0xF81C0FFE, 0xA9015FF8 },
  [0x063707D0] = { 0xA9BE57FE },
  [0x0637087C] = { 0xA9BF4FFE },
  [0x06374EAC] = { 0xA9BE57FE },
  [0x06375268] = { 0xF81F0FFE, 0x39449409 },
  [0x066AD760] = { 0x95E12C20 },
  [0x066AE898] = { 0x95E127D2 },
  [0x067F7DD8] = { 0xFC1E0FE8, 0xF90007FE },
  [0x072A3300] = { 0xA9BE57FE, 0xA9014FF4 },
  [0x072D2DC4] = { 0xD10103FF, 0xF9001BFE },
  [0x072D3190] = { 0xD10243FF },
  [0x073BE1E8] = { 0x9405982E },
  [0x073CAFF8] = { 0x97BE162E },
  [0x073CB020] = { 0x97BE1624 },
  [0x073CB04C] = { 0x1E203900 },
  [0x073CDC3C] = { 0xF81D0FFE, 0xA90157F6 },
  [0x073D66EC] = { 0x97BE27C3 },
  [0x073D6704] = { 0x97BE27BD },
  [0x073D6750] = { 0x51000408 },
  [0x073DECCC] = { 0xF81D0FFE, 0xA90157F6 },
  [0x073F3734] = { 0x9404C2E7 },
  [0x073F3780] = { 0x1E229001 },
  [0x073F8908] = { 0x360000C0 },
  [0x074040FC] = { 0x1E204D00 },
  [0x0740410C] = { 0x4EA81D00 },
  [0x07404A28] = { 0x1E200900 },
  [0x0740631C] = { 0xD10143FF },
  [0x07408C70] = { 0xF81F0FFE, 0xF9402408 },
  [0x07408CEC] = { 0xF81F0FFE, 0xF8454008 },
  [0x07408D68] = { 0xA9460408, 0xAA1F03E2 },
  [0x07408EF8] = { 0xF81F0FFE, 0xA94A8408 },
  [0x07493D9C] = { 0x2A1403E1 },
  [0x0749B720] = { 0xA9BF4FFE },
  [0x0749B748] = { 0xA9BF4FFE },
  [0x0749B858] = { 0x940222E0 },
  [0x0749B918] = { 0x6DBD23E9 },
  [0x0749B9E0] = { 0xD10383FF },
  [0x0749BBF4] = { 0x6DBC2BEB },
  [0x074A04D0] = { 0xD10303FF },
  [0x074A0A28] = { 0xD10283FF },
  [0x074A1010] = { 0x29412022 },
  [0x074A1BFC] = { 0xD10483FF },
  [0x074A216C] = { 0xD103C3FF },
  [0x074A2800] = { 0xD10383FF },
  [0x074A2E0C] = { 0xFC1C0FE8 },
  [0x074A30A0] = { 0xD10443FF },
  [0x074A3584] = { 0xD100C3FF },
  [0x074A3690] = { 0x12864008 },
  [0x074A36C8] = { 0xFC1D0FE8 },
  [0x074B6C6C] = { 0x1E204D00 },
  [0x074B6C74] = { 0xAA1503E0, 0xAA1F03E1, 0x9401BA1D },
  [0x074B6C80] = { 0xAA1503E0, 0xAA1F03E1 },
  [0x074B6C8C] = { 0x9401BFC8 },
  [0x074B6C9C] = { 0x9401BFCB },
  [0x074B6CA0] = { 0xAA1503E0, 0xAA1F03E1 },
  [0x074B6CAC] = { 0x9401B59D },
  [0x074B6CC0] = { 0xAA1503E0, 0xAA1F03E1 },
  [0x074B6CCC] = { 0x9401B597 },
  [0x074B6CDC] = { 0x9401C004 },
  [0x074B6DB0] = { 0x9401B9F4 },
  [0x074B6DC0] = { 0x9401BF65 },
  [0x074B6EA0] = { 0x1E204D00 },
  [0x074B6ED0] = { 0x1E210800 },
  [0x074E0FAC] = { 0xFC1E0FE8 },
  [0x07524290] = { 0x52800021, 0x17FFFFC3 },
  [0x075243D8] = { 0x52800541, 0x17FFFF71 },
  [0x07524408] = { 0x52800601, 0x17FFFF65 },
  [0x07524420] = { 0x52800661, 0x17FFFF5F },
  [0x07524508] = { 0x52800A01, 0x17FFFF25 },
  [0x0752548C] = { 0x97FFFB45 },
  [0x075256DC] = { 0x6DBC2BEB, 0x6D0123E9 },
  [0x0752597C] = { 0x97FFFA09 },
  [0x07525AE8] = { 0x97FFF9AE },
  [0x07525D48] = { 0x97FFF916 },
  [0x07525D58] = { 0x97FFF912 },
  [0x07525E64] = { 0x97FFF8CF },
  [0x07525EF8] = { 0x97FFF8AA },
  [0x075A3568] = { 0x9003F416, 0xB003A8F5, 0x3945B6C8, 0xF941A6B5, 0x2A0103F4, 0xAA0003F3, 0x370000C8, 0xB003A8E0, 0xF941A400, 0x97B485DB, 0x52800028, 0x3905B6C8, 0xF94002A0, 0xB9401E75 },
  [0x075A4528] = { 0x9003A8E8, 0xF941A508, 0xF9400100, 0xB940E008, 0x35000048, 0x97B4823C, 0x2A1403E0, 0xAA1603E1, 0x2A1503E2 },
  [0x0784B704] = { 0xD10143FF },
  [0x0784B890] = { 0xA9BD5FFE },
}

-- RVA cũ từ ver4.4.lua / ver4.6.lua (đã thay thế hoặc gỡ bỏ): chỉ dùng cho restoreAll() để dọn sạch nếu chạy đè trên cùng phiên game
local LEGACY_ORIG = {
  [0x074A1BC8] = { 0xF81E0FFE },             -- InGameCheckData.LocalCheck_V1_14 (từ v4.4, nhóm stealth)
  [0x074D2308] = { 0xA9BE57FE, 0xA9014FF4 }, -- InGameSystem.GetFlushAdditionTimeScale (battleSpeed đã gỡ ở v4.6.1, nhóm gameplay)
}
local LEGACY_STEALTH_RVAS = {
  [0x074A1BC8] = true,
}

local STEALTH_KEYS  = { stealth = true, stealthDeep = true, stealthEscape = true }
local STEALTH_ON_ORDER  = { "stealth", "stealthDeep", "stealthEscape" }
local STEALTH_OFF_ORDER = { "stealthEscape", "stealthDeep", "stealth" }

-- Các mục bật/tắt nhanh
local PATCHES = {
  stealth = {
    label = "Ẩn dấu vết & Chặn kiểm tra (28 điểm lõi)",
    targets = {
      -- CodeStage Detectors
      { rva = 0x06364028, ins = { 0x52800000, INS_RET } }, -- ObscuredCheatingDetector.get_ExistsAndIsRunning -> false
      { rva = 0x0636DE98, ins = { INS_RET } },             -- ObscuredCheatingDetector.TriggerDetection
      { rva = 0x0636E7E8, ins = { INS_RET } },             -- SpeedHackDetector.TriggerDetection
      { rva = 0x0636E98C, ins = { INS_RET } },             -- SpeedHackDetector.Update
      { rva = 0x0636EB64, ins = { 0x52800000, INS_RET } }, -- SpeedHackDetector.IsTicksCheated -> false
      { rva = 0x0637087C, ins = { INS_RET } },             -- TimeCheatingDetector.ReportCheckResult
      { rva = 0x063707D0, ins = { INS_RET } },             -- TimeCheatingDetector.TriggerDetection
      { rva = 0x06375268, ins = { 0x52800000, INS_RET } }, -- WallHackDetector.Detect -> false
      { rva = 0x06374EAC, ins = { INS_RET } },             -- WallHackDetector.TriggerDetection
      { rva = 0x0636D594, ins = { INS_RET } },             -- InjectionDetector.StartDetection()
      { rva = 0x0636D5FC, ins = { INS_RET } },             -- InjectionDetector.StartDetection(cb)
      -- SoundManager Obscured callback & reporter
      { rva = 0x072D3190, ins = { INS_RET } },             -- SoundManager.OnObsValChange
      { rva = 0x072D2DC4, ins = { 0x52800000, INS_RET } }, -- SoundManager.GetObsValChange -> false
      -- InGameCheckData (giữ nguyên LocalCheckStartTime để thời lượng trận tự nhiên)
      { rva = 0x0749B720, ins = { INS_RET } },             -- RecordC0
      { rva = 0x0749B748, ins = { INS_RET } },             -- RecordC3
      { rva = 0x0749B858, ins = { 0x1E2E1000 } },          -- RecordPlayerStats: GetBulletShapeRate -> 1.0f
      { rva = 0x0749B918, ins = { INS_RET } },             -- RefreshApRatio
      { rva = 0x0749B9E0, ins = { INS_RET } },             -- RefreshDef
      { rva = 0x0749BBF4, ins = { INS_RET } },             -- RefreshCri
      { rva = 0x074A1BFC, ins = { INS_RET } },             -- LocalCheckHitTotal
      { rva = 0x074A216C, ins = { INS_RET } },             -- LocalCheckFireCount
      { rva = 0x074A2800, ins = { INS_RET } },             -- LocalCheckSkillLearnData
      { rva = 0x074A2E0C, ins = { INS_RET } },             -- LocalCheckBulletRatio
      { rva = 0x074A04D0, ins = { INS_RET } },             -- RecordCollision (chặn cả CheckPlayerHitState & Update_PlayerStillDamage)
      { rva = 0x074A36C8, ins = { INS_RET } },             -- RecordWeaponReloading
      { rva = 0x074A30A0, ins = { INS_RET } },             -- AddBulletRatioDict (chặn gửi tỷ lệ đạn lên ThinkingData)
      -- ThinkingData Analytics
      { rva = 0x0784B890, ins = { INS_RET } },             -- TGAManager.send_cheat
      { rva = 0x0784B704, ins = { INS_RET } },             -- TGAManager.send_google_integrity
    },
  },
  stealthDeep = {
    label = "Ẩn sâu log đạn & bắn (4đ - tắt nếu muốn giữ log hit)",
    targets = {
      { rva = 0x074A0A28, ins = { INS_RET } },             -- InGameCheckData.RecordBulletHit
      { rva = 0x074A1010, ins = { INS_RET } },             -- InGameCheckData.RecordWaveEntity
      { rva = 0x074A3584, ins = { INS_RET } },             -- InGameCheckData.RecordWeaponFire
      { rva = 0x074A3690, ins = { INS_RET } },             -- InGameCheckData.RecordWeaponHitCount
    },
  },
  stealthEscape = {
    label = "Chặn EscapeChallenge.UpdateAntiCheat (1đ - giữ BossDuration=0)",
    targets = {
      { rva = 0x074E0FAC, ins = { INS_RET } },             -- EscapeChallengeGameModeController.UpdateAntiCheat
    },
  },
  def = {
    label = "Miễn sát thương (Tức thì)",
    targets = {
      { rva = 0x073F8908, ins = { INS_NOP } },             -- SurvivalMechanismCommonInvincible.HandleDamageFlowStep1_Intercept
      { rva = 0x07408EF8, ins = { 0x52800020, INS_RET } }, -- CombatComponentSpecialMode.get_GodMode -> true
    },
  },
  crit = {
    label = "Tỷ lệ chí mạng 100% + Roll X2",
    targets = {
      { rva = 0x074B6C80, ins = { 0x52A85908, 0x1E270101 } }, -- FlushEcsStats: s1 = 100.0f
      { rva = 0x074B6C8C, ins = { 0x1E204020 } },             -- FlushEcsStats: CriticalProb = 100.0f
      { rva = 0x07408D68, ins = { 0x52800020, INS_RET } },    -- CombatComponentSpecialMode.get_CritProbDouCalc -> true
    },
  },
  superCrit = {
    label = "Siêu chí mạng 100% (SuperCrit)",
    targets = {
      { rva = 0x074B6CA0, ins = { 0x52A85908, 0x1E270101 } }, -- FlushEcsStats: s1 = 100.0f
      { rva = 0x074B6CAC, ins = { 0x1E204020 } },             -- FlushEcsStats: SuperCriticalProb = 100.0f
    },
  },
  bossDmg = {
    label = "Sát thương Boss & Tinh anh (32x)",
    targets = {
      { rva = 0x074B6CDC, ins = { 0x1E27F000 } },          -- FlushEcsStats: AdditionBossElitePercent = 31.0f (32x)
    },
  },
  secKill = {
    label = "Kết liễu ngay khi trúng đòn (100%)",
    targets = {
      { rva = 0x074B6CC0, ins = { 0x52A85908, 0x1E270101 } }, -- FlushEcsStats: s1 = 100.0f
      { rva = 0x074B6CCC, ins = { 0x1E204020 } },             -- FlushEcsStats: SecKillProb = 100.0f
      { rva = 0x07408C70, ins = { 0x52800020, INS_RET } },    -- get_LowHpSecKillNormalAndElite -> true
      { rva = 0x07408CEC, ins = { 0x52800020, INS_RET } },    -- get_LowHpSecKillBoss -> true
    },
  },
  magnet = {
    label = "Hút đồ phạm vi lớn (31m)",
    targets = {
      { rva = 0x074B6DC0, ins = { 0x1E27F000 } },          -- FlushEcsStats: CollectRange = 31.0f
    },
  },
  exp = {
    label = "Tăng cấp nhanh (1 viên = 1 cấp - song song Nhân EXP)",
    targets = {
      { rva = 0x073CAFF8, ins = { 0x1E2C1000 } },          -- AddExp: expCap check 1 = 0.5f
      { rva = 0x073CB020, ins = { 0x1E2C1000 } },          -- AddExp: expCap check 2 = 0.5f
      { rva = 0x073CB04C, ins = { 0x1E283900 } },          -- AddExp: _exp = 0.0f
    },
  },
  freeRefresh = {
    label = "Đổi kỹ năng vô hạn (Ẩn đếm S4)",
    targets = {
      { rva = 0x073CDC3C, ins = { 0x52800120, INS_RET } }, -- GetLevelUpSkillRefreshCount -> 9
      { rva = 0x073D66EC, ins = { INS_NOP } },             -- SkillLearnPanelRefreshSkill: bỏ tăng S4
      { rva = 0x073D6704, ins = { INS_NOP } },             -- SkillLearnPanelRefreshSkill: bỏ tăng ReselectUseCount
      { rva = 0x073D6750, ins = { 0x2A0003E8 } },          -- SkillLearnPanelRefreshSkill: giữ lượt popup (mov w8, w0)
    },
  },
  smallHitbox = {
    label = "Thu nhỏ Hitbox Hero (Bán kính 0.25m - Né đạn dễ)",
    targets = {
      { rva = 0x074B6ED0, ins = { 0x1E2A1000 } },          -- FlushEcsStats (Hero): CollisionRadius = 0.25f
    },
  },
  aoePierce = {
    label = "Xuyên thấu AoE/Mono (31 lần, qua ToObscured)",
    targets = {
      { rva = 0x07525EF8, ins = { 0x1E27F000 } },          -- ToObscuredBulletStats: LifeDurability = 31.0f
    },
  },
  bulletPierce = {
    label = "Xuyên thấu đạn ToBulletStats (31 lần - Drone/FireBomb/Durian)",
    targets = {
      { rva = 0x07525AE8, ins = { 0x1E27F000 } },          -- ToBulletStats: LifeDurability = 31.0f
    },
  },
  skipAd = {
    label = "Bỏ qua quảng cáo (Nhận thẳng)",
    targets = {
      { rva = 0x072A3300, ins = { 0x52800020, INS_RET } }, -- rewarded_ads_isLoaded -> true
      { rva = 0x075A4528, ins = { 0xAA1603E0, 0xAA1F03E1, 0xAA1F03E2, 0x94000258, 0xAA1603E0, 0xAA1F03E1, 0xAA1F03E2, 0x9400019B, 0x1400002A } },
      { rva = 0x075A3568, ins = { 0xAA0003F3, 0x52800028, 0x3900C668, 0xAA1F03E1, 0xAA1F03E2, 0x94000044, 0xAA1303E0, 0xAA1F03E1, 0xAA1F03E2, 0x94000015, 0xA9424FF4, 0xA94157F6, 0xF84307FE, INS_RET } },
    },
  },
  antiDebuff = {
    label = "Miễn toàn bộ hiệu ứng xấu (Anti-Debuff)",
    targets = {
      { rva = 0x0740631C, ins = { INS_RET } },             -- CPlayerDebuffManager.ApplyDebuff -> RET
    },
  },
  noEnemyShield = {
    label = "Xóa khiên quái (EnemyShield = 0)",
    targets = {
      { rva = 0x0752548C, ins = { 0x1E2703E0 } },          -- StatsGroup.ToEntityStats+0xD4: EnemyShield = 0.0f
    },
  },
  freezeEnemy = {
    label = "Đóng băng di chuyển quái ECS (Follow + Straight)",
    targets = {
      { rva = 0x066AD760, ins = { 0x1E2703E0 } },          -- SEntityMoveCalculateFollow.OnUpdate: dt = 0.0f
      { rva = 0x066AE898, ins = { 0x1E2703E0 } },          -- SEntityMoveCalculateStraight.OnUpdate: dt = 0.0f
    },
  },
  fastPetRescue = {
    label = "Cứu Pet ngã siêu nhanh (32x)",
    targets = {
      { rva = 0x07524508, ins = { 0x1E2DF000, INS_RET } }, -- StatsGroup.GetRescueTimeRateReduce -> 0.96875f (1-r = 0.03125x)
    },
  },
}

local ORDER = {
  "stealth", "stealthDeep", "stealthEscape", "def", "antiDebuff", "crit", "superCrit", "bossDmg",
  "secKill", "noEnemyShield", "magnet", "exp", "freeRefresh", "smallHitbox", "freezeEnemy",
  "fastPetRescue", "aoePierce", "bulletPierce", "skipAd",
}

local function makeMoveTargets(fmovIns)
  return {
    { rva = 0x07404A28, ins = { fmovIns } }, -- CombatComponentMove.GetMoveSpeedValue+0x34 (ăn tức thì lên joystick)
    { rva = 0x074040FC, ins = { fmovIns } }, -- CombatComponentMove.StatsChanged+0xC8 (MoveSpeed)
    { rva = 0x0740410C, ins = { fmovIns } }, -- CombatComponentMove.StatsChanged+0xD8 (MoveSpeedUnLimit)
    { rva = 0x074B6EA0, ins = { fmovIns } }, -- FlushEcsStats (Hero): MoveSpeed
    { rva = 0x074B6C6C, ins = { fmovIns } }, -- FlushEcsStats (Pet/Ally): MoveSpeed
    { rva = 0x074B6DB0, ins = { fmovIns } }, -- FlushEcsStats: MoveSpeedUnLimit
  }
end

-- Các mục chọn theo mức / trần (giữ nguyên index cũ tương thích combo v4.2/v4.3/v4.4)
local TIERED = {
  atk = {
    label = "Lực đánh / Sát thương gốc (ATK)",
    displayOrder = { 1, 2, 5, 3, 4 }, -- hiển thị tăng dần: Gốc -> 100K -> 300K -> 1M -> 16.7M
    levels = {
      { name = "Gốc (Tắt)",         targets = nil },
      { name = "100K (An toàn)",    targets = { { rva = 0x074B6C74, ins = { 0x52A8F868, 0x1E270100, INS_NOP } } } },
      { name = "1M (Cao)",          targets = { { rva = 0x074B6C74, ins = { 0x52A92E88, 0x1E270100, INS_NOP } } } },
      { name = "16.7M (Tối đa)",    targets = { { rva = 0x074B6C74, ins = { 0x52A97008, 0x1E270100, INS_NOP } } } },
      { name = "300K (Trung bình)", targets = { { rva = 0x074B6C74, ins = { 0x52A91248, 0x1E270100, INS_NOP } } } },
    },
  },
  critDmg = {
    label = "Hệ số sát thương chí mạng",
    levels = {
      { name = "Gốc (Tắt)",   targets = nil },
      { name = "4x (Vừa)",    targets = { { rva = 0x074B6C9C, ins = { 0x1E221000 } } } },
      { name = "16x (Cao)",   targets = { { rva = 0x074B6C9C, ins = { 0x1E261000 } } } },
      { name = "31x (Tối đa)", targets = { { rva = 0x074B6C9C, ins = { 0x1E27F000 } } } },
    },
  },
  cd = {
    label = "Hồi chiêu vũ khí (giảm thời gian nạp đạn)",
    levels = {
      { name = "Gốc (Tắt)",          targets = nil },
      { name = "0.25 giây (Ổn định)", targets = { { rva = 0x067F7DD8, ins = { 0x1E2A1000, INS_RET } } } },
      { name = "0.125 giây (Tối đa)", targets = { { rva = 0x067F7DD8, ins = { 0x1E281000, INS_RET } } } },
    },
  },
  skillCd = {
    label = "Hồi chiêu kỹ năng chủ động (Active Skill)",
    levels = {
      { name = "Gốc (Tắt)",            targets = nil },
      { name = "1.0 giây (Nhanh)",     targets = { { rva = 0x075256DC, ins = { 0x1E2E1000, INS_RET } } } },
      { name = "0.5 giây (Rất nhanh)", targets = { { rva = 0x075256DC, ins = { 0x1E2C1000, INS_RET } } } },
      { name = "0.25 giây (Tối đa)",   targets = { { rva = 0x075256DC, ins = { 0x1E2A1000, INS_RET } } } },
    },
  },
  move = {
    label = "Tốc độ di chuyển Hero & Pet",
    levels = {
      { name = "Gốc (Tắt)",        targets = nil },
      { name = "12.0 (Vừa)",       targets = makeMoveTargets(0x1E251000) },
      { name = "16.0 (Nhanh)",     targets = makeMoveTargets(0x1E261000) },
      { name = "24.0 (Rất nhanh)", targets = makeMoveTargets(0x1E271000) },
    },
  },
  expRate = {
    label = "Hệ số nhân EXP (dùng riêng hoặc chung với 1 viên = 1 cấp)",
    levels = {
      { name = "Gốc (1x)", targets = nil },
      { name = "2.0x",     targets = { { rva = 0x073BE1E8, ins = { 0x1E201000 } } } },
      { name = "4.0x",     targets = { { rva = 0x073BE1E8, ins = { 0x1E221000 } } } },
      { name = "8.0x",     targets = { { rva = 0x073BE1E8, ins = { 0x1E241000 } } } },
      { name = "16.0x",    targets = { { rva = 0x073BE1E8, ins = { 0x1E261000 } } } },
    },
  },
  goldRate = {
    label = "Hệ số nhân Vàng nhặt trong trận",
    levels = {
      { name = "Gốc (1x)", targets = nil },
      { name = "2.0x",     targets = { { rva = 0x07524290, ins = { 0x1E201000, INS_RET } } } },
      { name = "4.0x",     targets = { { rva = 0x07524290, ins = { 0x1E221000, INS_RET } } } },
      { name = "8.0x",     targets = { { rva = 0x07524290, ins = { 0x1E241000, INS_RET } } } },
      { name = "16.0x",    targets = { { rva = 0x07524290, ins = { 0x1E261000, INS_RET } } } },
    },
  },
  shape = {
    label = "Phóng to kích thước đạn & chiêu thức",
    levels = {
      { name = "Gốc (Tắt)",                 targets = nil },
      { name = "2.0x (Vừa)",                targets = { { rva = 0x075243D8, ins = { 0x1E201000, INS_RET } } } },
      { name = "4.0x (Rộng - Khuyên dùng)", targets = { { rva = 0x075243D8, ins = { 0x1E221000, INS_RET } } } },
      { name = "8.0x (Toàn màn hình)",      targets = { { rva = 0x075243D8, ins = { 0x1E241000, INS_RET } } } },
    },
  },
  life = {
    label = "Thời gian tồn tại đạn & chiêu thức",
    levels = {
      { name = "Gốc (Tắt)",                   targets = nil },
      { name = "2.0x (Vừa)",                  targets = { { rva = 0x07524420, ins = { 0x1E201000, INS_RET } } } },
      { name = "4.0x (Lâu - Khuyên dùng)",    targets = { { rva = 0x07524420, ins = { 0x1E221000, INS_RET } } } },
      { name = "8.0x (Tối đa - dễ đầy đạn)", targets = { { rva = 0x07524420, ins = { 0x1E241000, INS_RET } } } },
    },
  },
  bspeed = {
    label = "Tốc độ đạn bay (chọn phạm vi áp dụng)",
    levels = {
      { name = "Gốc (Tắt)", targets = nil },
      { name = "2.0x (Vũ khí thường & AoE)", targets = {
        { rva = 0x07524408, ins = { 0x1E201000, INS_RET } },
        { rva = 0x07525D58, ins = { 0x1E201000 } },
      } },
      { name = "4.0x (Vũ khí thường & AoE)", targets = {
        { rva = 0x07524408, ins = { 0x1E221000, INS_RET } },
        { rva = 0x07525D58, ins = { 0x1E221000 } },
      } },
      { name = "2.0x (Toàn bộ vũ khí + Drone/Bom)", targets = {
        { rva = 0x07524408, ins = { 0x1E201000, INS_RET } },
        { rva = 0x07525D58, ins = { 0x1E201000 } },
        { rva = 0x0752597C, ins = { 0x1E201000 } },
      } },
      { name = "4.0x (Toàn bộ vũ khí + Drone/Bom)", targets = {
        { rva = 0x07524408, ins = { 0x1E221000, INS_RET } },
        { rva = 0x07525D58, ins = { 0x1E221000 } },
        { rva = 0x0752597C, ins = { 0x1E221000 } },
      } },
    },
  },
  aoeShape = {
    label = "Phóng to vòng AoE (Tỏi, Từ trường, vùng tỏa)",
    levels = {
      { name = "Gốc (Tắt)",   targets = nil },
      { name = "2.0x (Vừa)",  targets = { { rva = 0x07525D48, ins = { 0x1E201000 } } } },
      { name = "4.0x (Rộng)", targets = { { rva = 0x07525D48, ins = { 0x1E221000 } } } },
    },
  },
  aoeTick = {
    label = "Tốc độ nhịp sát thương vòng AoE (Tỏi / Từ trường)",
    levels = {
      { name = "Gốc (1x)",                   targets = nil },
      { name = "Nhanh 4 lần (nhịp 0.25x)",   targets = { { rva = 0x07525E64, ins = { 0x1E2A1000 } } } },
      { name = "Nhanh 8 lần (nhịp 0.125x)",  targets = { { rva = 0x07525E64, ins = { 0x1E281000 } } } },
    },
  },
  bossChest = {
    label = "Rương Boss luôn ra 3 hoặc 5 kỹ năng (full KN tự bù Thịt/Vàng)",
    levels = {
      { name = "Gốc (Ngẫu nhiên 1/3/5)", targets = nil },
      { name = "Luôn 3 kỹ năng",         targets = { { rva = 0x07493D9C, ins = { 0x52800061 } } } },
      { name = "Luôn 5 kỹ năng",         targets = { { rva = 0x07493D9C, ins = { 0x528000A1 } } } },
    },
  },
  skillMultiLvl = {
    label = "Số sao tăng mỗi lần chọn kỹ năng",
    levels = {
      { name = "Gốc (+1 sao / lần)",   targets = nil },
      { name = "+2 sao / lần",         targets = { { rva = 0x073DECCC, ins = { 0x52800020, INS_RET } } } },
      { name = "+3 sao / lần",         targets = { { rva = 0x073DECCC, ins = { 0x52800040, INS_RET } } } },
      { name = "Lên thẳng Max 5 sao",  targets = { { rva = 0x073DECCC, ins = { 0x52800080, INS_RET } } } },
    },
  },
  hpRegen = {
    label = "Hồi máu tự động (chạy cả khi đầy HP - tránh dùng với build máu thấp)",
    levels = {
      { name = "Gốc (Tắt)", targets = nil },
      { name = "16% HP mỗi 1 giây", targets = {
        { rva = 0x073F3734, ins = { 0x1E261000 } }, -- fmov s0, #16.0f
        { rva = 0x073F3780, ins = { 0x1E2E1001 } }, -- fmov s1, #1.0f
      } },
      { name = "31% HP mỗi 0.5 giây", targets = {
        { rva = 0x073F3734, ins = { 0x1E27F000 } }, -- fmov s0, #31.0f
        { rva = 0x073F3780, ins = { 0x1E2C1001 } }, -- fmov s1, #0.5f
      } },
    },
  },
}

local TIER_ORDER = {
  "atk", "critDmg", "cd", "skillCd", "move", "hpRegen", "bossChest",
  "skillMultiLvl", "expRate", "goldRate", "shape", "life", "bspeed", "aoeShape", "aoeTick",
}

-- Tập RVA thuộc nhóm stealth (dùng để restoreAll() luôn khôi phục stealth sau cùng)
local STEALTH_RVA_SET = {}
for k in pairs(STEALTH_KEYS) do
  for _, t in ipairs(PATCHES[k].targets) do
    STEALTH_RVA_SET[t.rva] = true
  end
end
for rva in pairs(LEGACY_STEALTH_RVAS) do
  STEALTH_RVA_SET[rva] = true
end

local state            = {}
local tierIdx          = {}
local cachedPid        = nil
local cachedIl2cpp     = nil
local syncedIl2cppBase = nil
local originals        = {}
local frozenItems      = {}
local savedCombos      = {}

local function resetLocalState()
  for _, k in ipairs(ORDER) do state[k] = false end
  for _, k in ipairs(TIER_ORDER) do tierIdx[k] = 1 end
  cachedIl2cpp     = nil
  syncedIl2cppBase = nil
  originals        = {}
  frozenItems      = {}
end

resetLocalState()

local function u32(v)
  if v < 0 then return v + 4294967296 end
  return v
end

local function fmtBase(base)
  return string.format("0x%X", base)
end

local function trim(s)
  if type(s) ~= "string" then return "" end
  return (s:gsub("^%s+", ""):gsub("%s+$", ""))
end

local function getTargetInfoSafe()
  local ok, info = pcall(gg.getTargetInfo)
  if ok and type(info) == "table" then return info end
  return nil
end

local function getTargetPid()
  local info = getTargetInfoSafe()
  if info and info.pid then return info.pid end
  return nil
end

local function ensureSession()
  local pid = getTargetPid()
  if pid ~= cachedPid then
    cachedPid = pid
    resetLocalState()
  end
  return pid
end

local function saveOrigCache()
  if not cachedPid or not cachedIl2cpp then return end
  local f = io.open(CACHE_PATH, "w")
  if not f then return end
  f:write("return {\n")
  f:write(string.format("  pid = %q,\n  base = %q,\n  orig = {\n", tostring(cachedPid), fmtBase(cachedIl2cpp)))
  for rva, dws in pairs(originals) do
    local parts = {}
    for i, dw in ipairs(dws) do
      parts[i] = tostring(dw)
    end
    f:write(string.format("    [%d] = { %s },\n", rva, table.concat(parts, ", ")))
  end
  f:write("  },\n}\n")
  f:close()
end

local function loadOrigCache(pid, base)
  local ok, chunk = pcall(loadfile, CACHE_PATH)
  if not ok or type(chunk) ~= "function" then return false end
  local ok2, data = pcall(chunk)
  if not ok2 or type(data) ~= "table" then return false end
  local baseOk = (data.base == fmtBase(base)) or (tostring(data.base) == tostring(base))
  if tostring(data.pid) ~= tostring(pid) or not baseOk or type(data.orig) ~= "table" then
    return false
  end
  for rva, dws in pairs(data.orig) do
    if not originals[rva] and type(dws) == "table" and #dws > 0 then
      originals[rva] = dws
    end
  end
  return true
end

local function clearOrigCache()
  pcall(os.remove, CACHE_PATH)
end

-- Lưu / tải danh sách Combo cá nhân
local function sanitizeCombo(raw)
  if type(raw) ~= "table" or type(raw.name) ~= "string" or trim(raw.name) == "" then
    return nil
  end
  local toggles = {}
  if type(raw.toggles) == "table" then
    for _, k in ipairs(ORDER) do
      if raw.toggles[k] == true then toggles[k] = true end
    end
  end
  local tiers = {}
  if type(raw.tiers) == "table" then
    for _, k in ipairs(TIER_ORDER) do
      local idx = tonumber(raw.tiers[k])
      if idx and idx >= 2 and idx <= #TIERED[k].levels then
        tiers[k] = math.floor(idx)
      end
    end
  end
  return {
    name    = trim(raw.name),
    toggles = toggles,
    tiers   = tiers,
  }
end

local function loadCombosFromPath(path)
  local ok, chunk = pcall(loadfile, path)
  if not ok or type(chunk) ~= "function" then return nil end
  local ok2, data = pcall(chunk)
  if not ok2 or type(data) ~= "table" then return nil end
  local out = {}
  for _, item in ipairs(data) do
    local c = sanitizeCombo(item)
    if c then
      out[#out + 1] = c
    end
  end
  return out
end

local function persistSavedCombos()
  local f = io.open(COMBO_PATH, "w")
  if not f then
    gg.alert("Không ghi được file lưu combo:\n" .. COMBO_PATH)
    return false
  end
  f:write("return {\n")
  for _, c in ipairs(savedCombos) do
    f:write("  {\n")
    f:write(string.format("    name = %q,\n", c.name))
    f:write("    toggles = { ")
    local tParts = {}
    for _, k in ipairs(ORDER) do
      if c.toggles[k] then
        tParts[#tParts + 1] = k .. " = true"
      end
    end
    f:write(table.concat(tParts, ", ") .. " },\n")
    f:write("    tiers = { ")
    local rParts = {}
    for _, k in ipairs(TIER_ORDER) do
      if c.tiers[k] and c.tiers[k] > 1 then
        rParts[#rParts + 1] = k .. " = " .. tostring(c.tiers[k])
      end
    end
    f:write(table.concat(rParts, ", ") .. " },\n")
    f:write("  },\n")
  end
  f:write("}\n")
  f:close()
  return true
end

local function loadSavedCombos()
  savedCombos = {}
  local cur = loadCombosFromPath(COMBO_PATH)
  if cur then
    savedCombos = cur
    return
  end
  for _, oldPath in ipairs(OLD_COMBO_PATHS) do
    local migrated = loadCombosFromPath(oldPath)
    if migrated and #migrated > 0 then
      savedCombos = migrated
      persistSavedCombos()
      return
    end
  end
end

local function countComboItems(c)
  local n = 0
  for _, k in ipairs(ORDER) do
    if c.toggles[k] then n = n + 1 end
  end
  for _, k in ipairs(TIER_ORDER) do
    if c.tiers[k] and c.tiers[k] > 1 then n = n + 1 end
  end
  return n
end

local function verifyIl2cppBase(base)
  if not base or base <= 0 then return false end
  local req = {}
  for i = 1, #IL2CPP_SIG1_DWS do
    req[#req + 1] = { address = base + IL2CPP_SIG1_RVA + (i - 1) * 4, flags = gg.TYPE_DWORD }
  end
  for i = 1, #IL2CPP_SIG2_DWS do
    req[#req + 1] = { address = base + IL2CPP_SIG2_RVA + (i - 1) * 4, flags = gg.TYPE_DWORD }
  end
  local ok, res = pcall(gg.getValues, req)
  if not ok or type(res) ~= "table" or #res ~= #req then return false end
  for i = 1, #IL2CPP_SIG1_DWS do
    if u32(res[i].value) ~= IL2CPP_SIG1_DWS[i] then return false end
  end
  local off = #IL2CPP_SIG1_DWS
  for i = 1, #IL2CPP_SIG2_DWS do
    if u32(res[off + i].value) ~= IL2CPP_SIG2_DWS[i] then return false end
  end
  return true
end

local function findBase(libName, textVas, verifier)
  local patterns = { libName, "*split_config.arm64*", "*base.apk*" }
  local seen = {}
  for _, pat in ipairs(patterns) do
    local ranges = gg.getRangesList(pat)
    if ranges then
      for _, r in ipairs(ranges) do
        local cands = { r.start }
        if r.state == "Xa" then
          for _, va in ipairs(textVas) do
            cands[#cands + 1] = r.start - va
          end
        end
        for _, base in ipairs(cands) do
          if not seen[base] then
            seen[base] = true
            if verifier(base) then
              return base
            end
          end
        end
      end
    end
  end
  return nil
end

local function getIl2cppBase(force)
  ensureSession()
  if cachedIl2cpp and not force then
    if verifyIl2cppBase(cachedIl2cpp) then return cachedIl2cpp end
    cachedIl2cpp = nil
    syncedIl2cppBase = nil
  end
  cachedIl2cpp = findBase(LIB_IL2CPP, { IL2CPP_TEXT_VA }, verifyIl2cppBase)
  return cachedIl2cpp
end

local function insMatchesMem(ins, memVals, offset)
  for i = 1, #ins do
    if u32(memVals[offset + i].value) ~= u32(ins[i]) then
      return false
    end
  end
  return true
end

-- Đồng bộ toàn bộ toggle + tier từ libil2cpp.so trong 1 batch (ưu tiên bậc có nhiều target nhất nếu có tập con, vd bspeed)
local function syncFromMemory(force)
  local pid = ensureSession()

  local il2Base = getIl2cppBase(false)
  if il2Base and (force or syncedIl2cppBase ~= il2Base) then
    if pid then loadOrigCache(pid, il2Base) end

    local req = {}
    local toggleSpans = {}
    for _, k in ipairs(ORDER) do
      local spans = {}
      for _, t in ipairs(PATCHES[k].targets) do
        local startIdx = #req
        for i = 1, #t.ins do
          req[#req + 1] = { address = il2Base + t.rva + (i - 1) * 4, flags = gg.TYPE_DWORD }
        end
        spans[#spans + 1] = { ins = t.ins, off = startIdx }
      end
      toggleSpans[k] = spans
    end

    local tierSpans = {}
    for _, k in ipairs(TIER_ORDER) do
      local lvls = TIERED[k].levels
      local rvaLen = {}
      for idx = 2, #lvls do
        if lvls[idx].targets then
          for _, t in ipairs(lvls[idx].targets) do
            if not rvaLen[t.rva] or #t.ins > rvaLen[t.rva] then
              rvaLen[t.rva] = #t.ins
            end
          end
        end
      end
      local spans = {}
      for rva, len in pairs(rvaLen) do
        local startIdx = #req
        for i = 1, len do
          req[#req + 1] = { address = il2Base + rva + (i - 1) * 4, flags = gg.TYPE_DWORD }
        end
        spans[rva] = startIdx
      end
      tierSpans[k] = spans
    end

    local ok, vals = pcall(gg.getValues, req)
    if ok and type(vals) == "table" and #vals == #req then
      for _, k in ipairs(ORDER) do
        local allOn = true
        for _, sp in ipairs(toggleSpans[k]) do
          if not insMatchesMem(sp.ins, vals, sp.off) then
            allOn = false
            break
          end
        end
        state[k] = allOn
      end

      for _, k in ipairs(TIER_ORDER) do
        local matched = 1
        local bestTargetCount = 0
        local lvls = TIERED[k].levels
        local spans = tierSpans[k]
        for idx = 2, #lvls do
          local targets = lvls[idx].targets
          if targets then
            local allOn = true
            for _, t in ipairs(targets) do
              local off = spans[t.rva]
              if not off or not insMatchesMem(t.ins, vals, off) then
                allOn = false
                break
              end
            end
            if allOn and #targets > bestTargetCount then
              matched = idx
              bestTargetCount = #targets
            end
          end
        end
        tierIdx[k] = matched
      end

      syncedIl2cppBase = il2Base
    end
  end
end

-- Ghi hàng loạt trong 1 lần gọi, bọc processPause/processResume
local function writeTargetsBatch(ops)
  if #ops == 0 then return true end
  local base = getIl2cppBase(false) or getIl2cppBase(true)
  if not base then
    gg.alert("Chưa tìm thấy libil2cpp.so khớp build " .. TARGET_BUILD .. ".\nHãy mở game bản v5.4.1 (1670) rồi thử lại.")
    return false
  end

  local needRead = {}
  local readMap = {}
  local seenRva = {}
  for _, op in ipairs(ops) do
    if op.enable then
      for _, t in ipairs(op.targets) do
        if not originals[t.rva] and not seenRva[t.rva] then
          seenRva[t.rva] = true
          if STATIC_ORIG[t.rva] and #STATIC_ORIG[t.rva] == #t.ins then
            originals[t.rva] = STATIC_ORIG[t.rva]
          else
            local startIdx = #needRead
            for i = 1, #t.ins do
              needRead[#needRead + 1] = { address = base + t.rva + (i - 1) * 4, flags = gg.TYPE_DWORD }
            end
            readMap[#readMap + 1] = { rva = t.rva, ins = t.ins, off = startIdx }
          end
        end
      end
    end
  end

  local origAdded = false
  if #needRead > 0 then
    local ok, res = pcall(gg.getValues, needRead)
    if not ok or type(res) ~= "table" or #res ~= #needRead then
      gg.alert("Đọc bộ nhớ libil2cpp.so thất bại.")
      return false
    end
    for _, item in ipairs(readMap) do
      if not insMatchesMem(item.ins, res, item.off) then
        local saved = {}
        for i = 1, #item.ins do
          saved[i] = res[item.off + i].value
        end
        originals[item.rva] = saved
        origAdded = true
      end
    end
  end

  local writeReq = {}
  local missingOrig = 0
  for _, op in ipairs(ops) do
    for _, t in ipairs(op.targets) do
      local addr = base + t.rva
      if op.enable then
        for i, dw in ipairs(t.ins) do
          writeReq[#writeReq + 1] = { address = addr + (i - 1) * 4, flags = gg.TYPE_DWORD, value = dw }
        end
      else
        local orig = STATIC_ORIG[t.rva] or LEGACY_ORIG[t.rva] or originals[t.rva]
        if orig then
          for i, dw in ipairs(orig) do
            writeReq[#writeReq + 1] = { address = addr + (i - 1) * 4, flags = gg.TYPE_DWORD, value = dw }
          end
        else
          missingOrig = missingOrig + 1
        end
      end
    end
  end

  if #writeReq > 0 then
    local okChk, alreadyPaused = pcall(gg.isProcessPaused)
    local didPause = false
    if not (okChk and alreadyPaused == true) then
      local okP, paused = pcall(gg.processPause)
      didPause = okP and paused == true
    end
    local ok, res = pcall(gg.setValues, writeReq)
    if didPause then pcall(gg.processResume) end
    if not ok or res ~= true then
      gg.alert("Ghi bộ nhớ libil2cpp.so thất bại.")
      return false
    end
  end

  if origAdded then
    saveOrigCache()
  end

  if missingOrig > 0 then
    gg.toast("Thiếu byte gốc (" .. missingOrig .. " RVA) — cần mở lại game để về gốc.")
    return false
  end
  return true
end

local function writeTargets(targets, enable)
  return writeTargetsBatch({ { targets = targets, enable = enable } })
end

local function appendTierDiffOps(ops, key, curIdx, wantIdx)
  if curIdx == wantIdx then return end
  local lvls = TIERED[key].levels
  if wantIdx == 1 then
    if curIdx > 1 and lvls[curIdx].targets then
      ops[#ops + 1] = { targets = lvls[curIdx].targets, enable = false }
    end
    return
  end
  if curIdx > 1 and lvls[curIdx].targets and lvls[wantIdx].targets then
    local newSet = {}
    for _, t in ipairs(lvls[wantIdx].targets) do newSet[t.rva] = true end
    local toRestore = {}
    for _, t in ipairs(lvls[curIdx].targets) do
      if not newSet[t.rva] then toRestore[#toRestore + 1] = t end
    end
    if #toRestore > 0 then
      ops[#ops + 1] = { targets = toRestore, enable = false }
    end
  end
  if lvls[wantIdx].targets then
    ops[#ops + 1] = { targets = lvls[wantIdx].targets, enable = true }
  end
end

local function setTier(key, idx)
  local curIdx = tierIdx[key]
  if curIdx == idx then return true end
  local ops = {}
  appendTierDiffOps(ops, key, curIdx, idx)
  if not writeTargetsBatch(ops) then return false end
  tierIdx[key] = idx
  return true
end

local function isScriptFreezeItem(item)
  if type(item) ~= "table" or type(item.name) ~= "string" then return false end
  return item.name:match("^%[v4[456]%]") ~= nil or item.name:match("^%[v461%]") ~= nil
end

local function countScriptFreezes()
  local ok, items = pcall(gg.getListItems)
  if ok and type(items) == "table" then
    local n = 0
    for _, it in ipairs(items) do
      if isScriptFreezeItem(it) then n = n + 1 end
    end
    return n
  end
  return #frozenItems
end

local function clearScriptFreezes()
  local toRemove = {}
  local seenAddr = {}
  local ok, items = pcall(gg.getListItems)
  if ok and type(items) == "table" then
    for _, it in ipairs(items) do
      if isScriptFreezeItem(it) then
        toRemove[#toRemove + 1] = it
        seenAddr[it.address] = true
      end
    end
  end
  for _, it in ipairs(frozenItems) do
    if not seenAddr[it.address] then
      toRemove[#toRemove + 1] = it
    end
  end
  if #toRemove > 0 then
    pcall(gg.removeListItems, toRemove)
  end
  frozenItems = {}
end

-- Khôi phục toàn phần bằng cách đối chiếu trực tiếp mọi RVA trong STATIC_ORIG + LEGACY_ORIG + originals
-- Trả nhóm gameplay trước, trả nhóm stealth sau cùng (dọn sạch cả patch bị lệch/dở dang hoặc sót từ v4.4/v4.6)
local function restoreAll()
  local base = getIl2cppBase(false) or getIl2cppBase(true)
  if not base then
    clearScriptFreezes()
    gg.clearResults()
    gg.alert("Chưa tìm thấy libil2cpp.so khớp build " .. TARGET_BUILD .. ".\nKhông thể khôi phục bộ nhớ về mặc định (đã giữ lại cache byte gốc).")
    return false
  end

  local restoredAll = true
  local allOrig = {}
  for rva, dws in pairs(STATIC_ORIG) do allOrig[rva] = dws end
  for rva, dws in pairs(LEGACY_ORIG) do
    if not allOrig[rva] then allOrig[rva] = dws end
  end
  for rva, dws in pairs(originals) do
    if not allOrig[rva] then allOrig[rva] = dws end
  end

  local req = {}
  local meta = {}
  for rva, dws in pairs(allOrig) do
    local startIdx = #req
    for i = 1, #dws do
      req[#req + 1] = { address = base + rva + (i - 1) * 4, flags = gg.TYPE_DWORD }
    end
    meta[#meta + 1] = { rva = rva, dws = dws, off = startIdx }
  end

  local gameTargets = {}
  local stealthTargets = {}
  local ok, vals = pcall(gg.getValues, req)
  if ok and type(vals) == "table" and #vals == #req then
    for _, it in ipairs(meta) do
      if not insMatchesMem(it.dws, vals, it.off) then
        local t = { rva = it.rva, ins = it.dws }
        if STEALTH_RVA_SET[it.rva] then
          stealthTargets[#stealthTargets + 1] = t
        else
          gameTargets[#gameTargets + 1] = t
        end
      end
    end
  else
    -- Nếu đọc kiểm tra lỗi, fallback trả toàn bộ những mục đang đánh dấu bật
    for _, k in ipairs(ORDER) do
      if state[k] then
        for _, t in ipairs(PATCHES[k].targets) do
          if STEALTH_KEYS[k] then
            stealthTargets[#stealthTargets + 1] = t
          else
            gameTargets[#gameTargets + 1] = t
          end
        end
      end
    end
    for _, k in ipairs(TIER_ORDER) do
      local cur = tierIdx[k]
      if cur > 1 and TIERED[k].levels[cur].targets then
        for _, t in ipairs(TIERED[k].levels[cur].targets) do
          gameTargets[#gameTargets + 1] = t
        end
      end
    end
  end

  if #gameTargets > 0 then
    if not writeTargetsBatch({ { targets = gameTargets, enable = false } }) then
      restoredAll = false
    end
  end
  if #stealthTargets > 0 then
    if not writeTargetsBatch({ { targets = stealthTargets, enable = false } }) then
      restoredAll = false
    end
  end

  if restoredAll then
    for _, k in ipairs(ORDER) do state[k] = false end
    for _, k in ipairs(TIER_ORDER) do tierIdx[k] = 1 end
  else
    syncFromMemory(true)
  end

  clearScriptFreezes()
  if restoredAll then
    clearOrigCache()
  end
  gg.clearResults()
  return restoredAll
end

local function countActive()
  local n = 0
  for _, k in ipairs(ORDER) do
    if state[k] then n = n + 1 end
  end
  for _, k in ipairs(TIER_ORDER) do
    if tierIdx[k] > 1 then n = n + 1 end
  end
  return n
end

local function countActiveGameplay()
  local n = 0
  for _, k in ipairs(ORDER) do
    if not STEALTH_KEYS[k] and state[k] then n = n + 1 end
  end
  for _, k in ipairs(TIER_ORDER) do
    if tierIdx[k] > 1 then n = n + 1 end
  end
  return n
end

local function formatStealthTag()
  local parts = {}
  if state.stealth then parts[#parts + 1] = "28" end
  if state.stealthDeep then parts[#parts + 1] = "+4" end
  if state.stealthEscape then parts[#parts + 1] = "+EC" end
  if #parts == 0 then return "Ẩn:OFF" end
  if not state.stealth then
    return "Ẩn:LẺ(" .. table.concat(parts, "") .. ")"
  end
  return "Ẩn:" .. table.concat(parts, "")
end

local function formatStealthDetail()
  local parts = {}
  if state.stealth then parts[#parts + 1] = "28 lõi" end
  if state.stealthDeep then parts[#parts + 1] = "4 sâu" end
  if state.stealthEscape then parts[#parts + 1] = "1 Escape" end
  if #parts == 0 then return "CHƯA BẬT" end
  if not state.stealth then
    return "CHỈ BẬT LẺ (" .. table.concat(parts, " + ") .. " — thiếu 28 lõi!)"
  end
  return "ĐANG BẬT (" .. table.concat(parts, " + ") .. ")"
end

local function comboHasGameplay(wantToggles, wantTiers)
  for _, k in ipairs(ORDER) do
    if not STEALTH_KEYS[k] and wantToggles[k] == true then return true end
  end
  for _, k in ipairs(TIER_ORDER) do
    if (wantTiers[k] or 1) > 1 then return true end
  end
  return false
end

-- Áp dụng preset/combo toàn phần: bật stealth trước, chỉnh gameplay giữa, tắt stealth sau cùng nếu cần
local function applyPreset(cfg)
  syncFromMemory(false)
  local rawToggles = cfg.toggles or {}
  local wantTiers  = cfg.tiers or {}
  local wantToggles = {}
  for k, v in pairs(rawToggles) do
    wantToggles[k] = v
  end

  if wantToggles.stealth ~= true and comboHasGameplay(wantToggles, wantTiers) then
    if state.stealth then
      local ask = gg.alert(
        "Combo này không bật Ẩn dấu vết (28 điểm lõi) nhưng có bật tính năng gameplay.\nBạn muốn giữ Ẩn 28đ hay tắt theo combo?",
        "Giữ Ẩn 28đ + Áp dụng", "Tắt Ẩn theo combo", "Hủy"
      )
      if ask == 0 or ask == 3 then return false end
      if ask == 1 then wantToggles.stealth = true end
    else
      local ask = gg.alert(
        "Combo này không bật Ẩn dấu vết (28 điểm lõi) nhưng có bật tính năng gameplay.\nNên bật Ẩn 28đ trước khi áp dụng.",
        "Bật Ẩn 28đ + Áp dụng", "Áp dụng không Ẩn", "Hủy"
      )
      if ask == 0 or ask == 3 then return false end
      if ask == 1 then wantToggles.stealth = true end
    end
  end

  -- Bước 1: bật nhóm stealth trước khi bật bất kỳ patch gameplay nào
  local enableStealthOps = {}
  local enableStealthKeys = {}
  for _, k in ipairs(STEALTH_ON_ORDER) do
    if wantToggles[k] == true and not state[k] then
      enableStealthOps[#enableStealthOps + 1] = { targets = PATCHES[k].targets, enable = true }
      enableStealthKeys[#enableStealthKeys + 1] = k
    end
  end
  if #enableStealthOps > 0 then
    if not writeTargetsBatch(enableStealthOps) then
      syncFromMemory(true)
      return false
    end
    for _, k in ipairs(enableStealthKeys) do state[k] = true end
  end

  -- Bước 2: áp dụng toàn bộ toggle gameplay + tier
  local ops = {}
  local pendingToggles = {}
  local pendingTiers = {}

  for _, k in ipairs(ORDER) do
    if not STEALTH_KEYS[k] then
      local want = wantToggles[k] == true
      if state[k] ~= want then
        ops[#ops + 1] = { targets = PATCHES[k].targets, enable = want }
        pendingToggles[k] = want
      end
    end
  end

  for _, k in ipairs(TIER_ORDER) do
    local wantIdx = wantTiers[k] or 1
    if tierIdx[k] ~= wantIdx then
      appendTierDiffOps(ops, k, tierIdx[k], wantIdx)
      pendingTiers[k] = wantIdx
    end
  end

  if #ops > 0 then
    if not writeTargetsBatch(ops) then
      syncFromMemory(true)
      return false
    end
    for k, v in pairs(pendingToggles) do state[k] = v end
    for k, v in pairs(pendingTiers) do tierIdx[k] = v end
  end

  -- Bước 3: nếu preset yêu cầu tắt nhóm stealth thì tắt sau cùng
  local disableStealthOps = {}
  local disableStealthKeys = {}
  for _, k in ipairs(STEALTH_OFF_ORDER) do
    if wantToggles[k] ~= true and state[k] then
      disableStealthOps[#disableStealthOps + 1] = { targets = PATCHES[k].targets, enable = false }
      disableStealthKeys[#disableStealthKeys + 1] = k
    end
  end
  if #disableStealthOps > 0 then
    if not writeTargetsBatch(disableStealthOps) then
      syncFromMemory(true)
      return false
    end
    for _, k in ipairs(disableStealthKeys) do state[k] = false end
  end

  if cfg.toast then
    gg.toast(cfg.toast)
  elseif cfg.name then
    gg.toast("Đã áp dụng combo: " .. cfg.name)
  end
  return true
end

-- Combo 1: PvE Đi Ải An Toàn — giữ ATK gốc, ẩn 28 điểm lõi, chống debuff, rương Boss 3 KN
local PRESET_PVE_SAFE = {
  toggles = { stealth = true, def = true, antiDebuff = true, crit = true, superCrit = true, magnet = true, freeRefresh = true },
  tiers   = { critDmg = 2, cd = 2, shape = 2, bossChest = 2 },
  toast   = "Combo PvE An Toàn ON (Ẩn 28 lõi + ATK gốc + Bất tử/Chống debuff + Crit + Hồi chiêu 0.25s + To 2x + Rương 3 KN).",
}

-- Combo 2: Leo Ải Nhanh — 1M ATK + Rương 5 KN + Chọn KN +2 sao + Xóa khiên quái + ẩn 28 lõi (tắt stealthDeep mặc định)
local PRESET_FAST = {
  toggles = { stealth = true, def = true, antiDebuff = true, noEnemyShield = true, magnet = true, freeRefresh = true },
  tiers   = { atk = 3, cd = 2, move = 2, shape = 2, bossChest = 3, skillMultiLvl = 2 },
  toast   = "Combo Leo Ải Nhanh ON (Ẩn 28 lõi + 1M ATK + Rương 5 KN + Chọn KN +2 sao + Xóa khiên quái).",
}

-- Combo 3: Xả Toàn Màn — Clear cực nhanh + Rương 5 KN + Max 5 sao mỗi lần chọn + ẩn 28+4 sâu
local PRESET_CLEAR = {
  toggles = { stealth = true, stealthDeep = true, def = true, antiDebuff = true, noEnemyShield = true, crit = true, superCrit = true, bossDmg = true, magnet = true, freeRefresh = true },
  tiers   = { atk = 3, cd = 3, skillCd = 3, move = 3, shape = 3, life = 3, bossChest = 3, skillMultiLvl = 4 },
  toast   = "Combo Xả Toàn Màn ON (Ẩn 28+4 + 1M ATK + Rương 5 KN + Max 5 sao + To/Tồn tại 4x + Hồi chiêu 0.125s).",
}

local function captureCurrentCombo(name)
  local toggles = {}
  for _, k in ipairs(ORDER) do
    if state[k] then toggles[k] = true end
  end
  local tiers = {}
  for _, k in ipairs(TIER_ORDER) do
    if tierIdx[k] > 1 then tiers[k] = tierIdx[k] end
  end
  return {
    name    = name,
    toggles = toggles,
    tiers   = tiers,
  }
end

local function findComboByName(name)
  for i, c in ipairs(savedCombos) do
    if c.name == name then return i end
  end
  return nil
end

local TIER_BADGES = {
  atk           = { "Gốc", "100K", "1M", "16.7M", "300K" },
  critDmg       = { "Gốc", "4x", "16x", "31x" },
  cd            = { "Gốc", "0.25s", "0.125s" },
  skillCd       = { "Gốc", "1.0s", "0.5s", "0.25s" },
  move          = { "Gốc", "12.0", "16.0", "24.0" },
  hpRegen       = { "Gốc", "16%/1s", "31%/0.5s" },
  bossChest     = { "Gốc", "3 KN", "5 KN" },
  skillMultiLvl = { "+1s", "+2s", "+3s", "Max 5s" },
  expRate       = { "1x", "2x", "4x", "8x", "16x" },
  goldRate      = { "1x", "2x", "4x", "8x", "16x" },
  shape         = { "Gốc", "2x", "4x", "8x" },
  life          = { "Gốc", "2x", "4x", "8x" },
  bspeed        = { "Gốc", "2x Cơ bản", "4x Cơ bản", "2x Full", "4x Full" },
  aoeShape      = { "Gốc", "2x", "4x" },
  aoeTick       = { "1x", "4x nhanh", "8x nhanh" },
}

-- Bố cục menu theo nhóm gameplay (tách biệt khỏi bảng PATCHES/TIERED để giữ tương thích 100% file combo)
local MENU_GROUPS = {
  {
    id = "stealth",
    title = "Bảo vệ & Ẩn dấu vết",
    isStealth = true,
    items = {
      { kind = "toggle", key = "stealth",       short = "Ẩn dấu vết & Chặn kiểm tra (28 lõi)" },
      { kind = "toggle", key = "stealthDeep",   short = "Chặn ghi log bắn/trúng đạn (4 điểm sâu)" },
      { kind = "toggle", key = "stealthEscape", short = "Chặn kiểm tra chế độ Escape (BossDur=0)" },
    },
  },
  {
    id = "combat",
    title = "Sát thương & Chiến đấu",
    items = {
      { kind = "tier",   key = "atk",           short = "Lực đánh / Sát thương gốc (ATK)" },
      { kind = "toggle", key = "crit",          short = "Chí mạng 100% (Roll lại X2)" },
      { kind = "tier",   key = "critDmg",       short = "Hệ số sát thương chí mạng" },
      { kind = "toggle", key = "superCrit",     short = "Siêu chí mạng 100%" },
      { kind = "toggle", key = "bossDmg",       short = "Sát thương Boss & Tinh anh (32x)" },
      { kind = "toggle", key = "secKill",       short = "Kết liễu ngay khi trúng đòn (100%)" },
      { kind = "toggle", key = "noEnemyShield", short = "Xóa khiên quái thường (Khiên = 0)" },
    },
  },
  {
    id = "weapon",
    title = "Vũ khí, Chiêu & AoE",
    items = {
      { kind = "tier",   key = "cd",           short = "Hồi chiêu vũ khí (bắn liên tục)" },
      { kind = "tier",   key = "skillCd",      short = "Hồi chiêu kỹ năng chủ động" },
      { kind = "tier",   key = "shape",        short = "Phóng to phạm vi chiêu thức" },
      { kind = "tier",   key = "life",         short = "Tăng thời gian tồn tại đạn/chiêu" },
      { kind = "tier",   key = "bspeed",       short = "Tốc độ đạn bay" },
      { kind = "toggle", key = "bulletPierce", short = "Đạn xuyên 31 mục tiêu (Drone/Bom/Sầu riêng)" },
      { kind = "tier",   key = "aoeShape",     short = "Vòng AoE to hơn (Tỏi / Từ trường)" },
      { kind = "tier",   key = "aoeTick",      short = "Vòng AoE gây sát thương nhanh hơn" },
      { kind = "toggle", key = "aoePierce",    short = "Chiêu AoE/Mono xuyên 31 mục tiêu" },
    },
  },
  {
    id = "survival",
    title = "Sinh tồn, Quái & Pet",
    items = {
      { kind = "toggle", key = "def",           short = "Bất tử / Miễn sát thương (Bật ăn ngay)" },
      { kind = "tier",   key = "hpRegen",       short = "Hồi máu tự động nhanh" },
      { kind = "toggle", key = "antiDebuff",    short = "Miễn hiệu ứng xấu (độc, làm chậm...)" },
      { kind = "toggle", key = "smallHitbox",   short = "Thu nhỏ vùng trúng đạn Hero (0.25m)" },
      { kind = "tier",   key = "move",          short = "Tốc độ chạy (Hero + Pet)" },
      { kind = "toggle", key = "freezeEnemy",   short = "Đóng băng quái thường (Boss vẫn đi)" },
      { kind = "toggle", key = "fastPetRescue", short = "Cứu Pet bị hạ siêu nhanh (~0.16s)" },
    },
  },
  {
    id = "farm",
    title = "Farm, Rương & Tiện ích",
    items = {
      { kind = "tier",   key = "bossChest",     short = "Rương Boss nhiều kỹ năng (3 hoặc 5)" },
      { kind = "tier",   key = "skillMultiLvl", short = "Tăng nhiều sao mỗi lần chọn kỹ năng" },
      { kind = "toggle", key = "exp",           short = "Lên cấp tức thì (1 viên EXP = 1 cấp)" },
      { kind = "tier",   key = "expRate",       short = "Nhân lượng EXP nhặt được (2x–16x)" },
      { kind = "tier",   key = "goldRate",      short = "Nhân Vàng rơi trong trận (2x–16x)" },
      { kind = "toggle", key = "magnet",        short = "Hút EXP & đồ phạm vi lớn (31m)" },
      { kind = "toggle", key = "freeRefresh",   short = "Làm mới chọn kỹ năng vô hạn (ẩn đếm)" },
      { kind = "toggle", key = "skipAd",        short = "Bỏ qua quảng cáo (nhận thưởng ngay)" },
    },
  },
}

local BUILTIN_PRESETS = {
  { label = "PvE An Toàn (Ẩn 28 lõi | ATK gốc | Rương 3 KN)",      cfg = PRESET_PVE_SAFE },
  { label = "Leo Ải Nhanh (Ẩn 28 lõi | 1M ATK | Rương 5 KN | +2s)", cfg = PRESET_FAST },
  { label = "Xả Toàn Màn (Ẩn 28+4 | 1M ATK | Rương 5 KN | Max 5s)", cfg = PRESET_CLEAR },
}

local function formatStealthBracket()
  local parts = {}
  if state.stealth then parts[#parts + 1] = "28" end
  if state.stealthDeep then parts[#parts + 1] = "+4" end
  if state.stealthEscape then parts[#parts + 1] = "+EC" end
  if #parts == 0 then return "TẮT" end
  if not state.stealth then
    return "LẺ: " .. table.concat(parts, "")
  end
  if not state.stealthEscape then
    return table.concat(parts, "") .. "đ"
  end
  return table.concat(parts, "")
end

local function countGroupActive(group)
  local n = 0
  for _, it in ipairs(group.items) do
    if it.kind == "toggle" then
      if state[it.key] then n = n + 1 end
    elseif it.kind == "tier" then
      if tierIdx[it.key] > 1 then n = n + 1 end
    end
  end
  return n
end

local function formatGroupItem(it)
  if it.kind == "toggle" then
    return (state[it.key] and "[BẬT] " or "[TẮT] ") .. it.short
  end
  local idx = tierIdx[it.key]
  if idx <= 1 then
    return "[Gốc] " .. it.short
  end
  local badges = TIER_BADGES[it.key]
  local tag = (badges and badges[idx]) or TIERED[it.key].levels[idx].name
  return "[BẬT: " .. tag .. "] " .. it.short
end

local function matchesPreset(cfg)
  local wt = cfg.toggles or {}
  local wr = cfg.tiers or {}
  for _, k in ipairs(ORDER) do
    if (state[k] == true) ~= (wt[k] == true) then return false end
  end
  for _, k in ipairs(TIER_ORDER) do
    if tierIdx[k] ~= (wr[k] or 1) then return false end
  end
  return true
end

local function formatActiveSummary()
  local lines = {}
  for _, g in ipairs(MENU_GROUPS) do
    local gLines = {}
    for _, it in ipairs(g.items) do
      if it.kind == "toggle" and state[it.key] then
        gLines[#gLines + 1] = "  - " .. it.short
      elseif it.kind == "tier" and tierIdx[it.key] > 1 then
        local lv = TIERED[it.key].levels[tierIdx[it.key]]
        gLines[#gLines + 1] = "  - " .. it.short .. ": " .. lv.name
      end
    end
    if #gLines > 0 then
      lines[#lines + 1] = "[" .. g.title .. "]"
      for _, l in ipairs(gLines) do
        lines[#lines + 1] = l
      end
    end
  end
  if #lines == 0 then
    return "Chưa có tính năng nào đang bật."
  end
  return table.concat(lines, "\n")
end

local function ensureStealthBeforeEnable(actionDesc)
  if state.stealth then return true end
  local ask = gg.alert(
    "Ẩn dấu vết (28 điểm lõi) đang TẮT.\nNên bật Ẩn 28đ trước khi " .. actionDesc .. ".",
    "Bật Ẩn 28đ + Tiếp tục", "Chỉ tiếp tục", "Hủy"
  )
  if ask == 0 or ask == 3 then return false end
  if ask == 1 then
    if not writeTargets(PATCHES.stealth.targets, true) then
      syncFromMemory(true)
      return false
    end
    state.stealth = true
  end
  return true
end

local function disableGameplayOnly()
  syncFromMemory(false)
  local ops = {}
  local offToggles = {}
  local offTiers = {}
  for _, k in ipairs(ORDER) do
    if not STEALTH_KEYS[k] and state[k] then
      ops[#ops + 1] = { targets = PATCHES[k].targets, enable = false }
      offToggles[#offToggles + 1] = k
    end
  end
  for _, k in ipairs(TIER_ORDER) do
    local cur = tierIdx[k]
    if cur > 1 and TIERED[k].levels[cur].targets then
      ops[#ops + 1] = { targets = TIERED[k].levels[cur].targets, enable = false }
      offTiers[#offTiers + 1] = k
    end
  end
  if #ops == 0 then
    gg.toast("Không có mục gameplay nào đang bật.")
    return true
  end
  if not writeTargetsBatch(ops) then
    syncFromMemory(true)
    return false
  end
  for _, k in ipairs(offToggles) do state[k] = false end
  for _, k in ipairs(offTiers) do tierIdx[k] = 1 end
  gg.toast("Đã tắt " .. (#offToggles + #offTiers) .. " mục gameplay (giữ nguyên Ẩn dấu vết).")
  return true
end

local function disableGroup(group)
  if group.isStealth then
    if state.stealth then
      local gp = countActiveGameplay()
      if gp > 0 then
        local ask = gg.alert(
          "Vẫn còn " .. gp .. " mục gameplay đang BẬT.\nChắc chắn muốn tắt toàn bộ nhóm Bảo vệ & Ẩn dấu vết?",
          "Vẫn tắt", "Giữ lại"
        )
        if ask ~= 1 then return end
      end
    end
    local ops = {}
    local keys = {}
    for _, k in ipairs(STEALTH_OFF_ORDER) do
      if state[k] then
        ops[#ops + 1] = { targets = PATCHES[k].targets, enable = false }
        keys[#keys + 1] = k
      end
    end
    if #ops == 0 then return end
    if writeTargetsBatch(ops) then
      for _, k in ipairs(keys) do state[k] = false end
      gg.toast("Đã tắt " .. #keys .. " mục trong nhóm " .. group.title .. ".")
    else
      syncFromMemory(true)
    end
    return
  end

  local ops = {}
  local offToggles = {}
  local offTiers = {}
  for _, it in ipairs(group.items) do
    if it.kind == "toggle" and state[it.key] then
      ops[#ops + 1] = { targets = PATCHES[it.key].targets, enable = false }
      offToggles[#offToggles + 1] = it.key
    elseif it.kind == "tier" and tierIdx[it.key] > 1 then
      local cur = tierIdx[it.key]
      if TIERED[it.key].levels[cur].targets then
        ops[#ops + 1] = { targets = TIERED[it.key].levels[cur].targets, enable = false }
        offTiers[#offTiers + 1] = it.key
      end
    end
  end
  if #ops == 0 then return end
  if writeTargetsBatch(ops) then
    for _, k in ipairs(offToggles) do state[k] = false end
    for _, k in ipairs(offTiers) do tierIdx[k] = 1 end
    gg.toast("Đã tắt " .. (#offToggles + #offTiers) .. " mục trong nhóm " .. group.title .. ".")
  else
    syncFromMemory(true)
  end
end

local function toggleSingleItem(it)
  local key = it.key
  local nextVal = not state[key]

  if key == "stealth" and not nextVal then
    local gp = countActiveGameplay()
    if gp > 0 then
      local ask = gg.alert(
        "Vẫn còn " .. gp .. " mục gameplay đang BẬT.\nChắc chắn muốn tắt Ẩn dấu vết (28đ lõi)?",
        "Vẫn tắt", "Giữ Ẩn 28đ"
      )
      if ask ~= 1 then return end
    end
  elseif nextVal and not STEALTH_KEYS[key] then
    if not ensureStealthBeforeEnable("bật " .. it.short) then return end
  end

  if writeTargets(PATCHES[key].targets, nextVal) then
    state[key] = nextVal
    gg.toast(it.short .. ": " .. (nextVal and "BẬT" or "TẮT"))
  else
    syncFromMemory(true)
  end
end

local function pickTierItem(it)
  local key = it.key
  local t = TIERED[key]
  local orderMap = {}
  if t.displayOrder then
    for i, realIdx in ipairs(t.displayOrder) do
      orderMap[i] = realIdx
    end
  else
    for i = 1, #t.levels do
      orderMap[i] = i
    end
  end

  local sub = {}
  for i, realIdx in ipairs(orderMap) do
    local lv = t.levels[realIdx]
    sub[i] = (realIdx == tierIdx[key] and "-> " or "   ") .. lv.name
  end
  sub[#sub + 1] = "Quay lại"

  local sc = gg.choice(sub, nil, t.label)
  if not sc or sc == #sub then return end

  local realIdx = orderMap[sc]
  if realIdx == tierIdx[key] then return end

  if realIdx > 1 then
    if not ensureStealthBeforeEnable("chỉnh " .. it.short) then return end
  end

  if setTier(key, realIdx) then
    gg.toast(it.short .. ": " .. t.levels[realIdx].name)
  else
    syncFromMemory(true)
  end
end

local function menuGroup(group)
  while true do
    syncFromMemory(false)
    local active = countGroupActive(group)
    local items = {}
    for i, it in ipairs(group.items) do
      items[i] = formatGroupItem(it)
    end
    local idxDisableAll = nil
    if active > 0 then
      idxDisableAll = #items + 1
      items[idxDisableAll] = "Tắt hết nhóm này (" .. active .. " mục)"
    end
    local idxBack = #items + 1
    items[idxBack] = "Quay lại"

    local title = string.format("%s (%d/%d) | %s", group.title, active, #group.items, formatStealthTag())
    local c = gg.choice(items, nil, title)
    if not c then return "close" end
    if c == idxBack then return "back" end

    if idxDisableAll and c == idxDisableAll then
      disableGroup(group)
    elseif c <= #group.items then
      local it = group.items[c]
      if it.kind == "toggle" then
        toggleSingleItem(it)
      else
        pickTierItem(it)
      end
    end
  end
end

local function manageSavedCombos()
  if #savedCombos == 0 then
    gg.toast("Chưa có combo cá nhân nào.")
    return
  end
  while #savedCombos > 0 do
    local items = {}
    for i, c in ipairs(savedCombos) do
      items[i] = string.format("%d. %s (%d mục)", i, c.name, countComboItems(c))
    end
    items[#items + 1] = "Quay lại"

    local pick = gg.choice(items, nil, "Chọn combo cần sửa/xóa")
    if not pick or pick == #items then return end

    local target = savedCombos[pick]
    local act = gg.choice({
      "Ghi đè bằng trạng thái hiện tại",
      "Đổi tên",
      "Xóa combo này",
      "Quay lại",
    }, nil, "Quản lý: " .. target.name)

    if act == 1 then
      local prev = savedCombos[pick]
      savedCombos[pick] = captureCurrentCombo(target.name)
      if persistSavedCombos() then
        gg.toast("Đã ghi đè combo: " .. target.name)
      else
        savedCombos[pick] = prev
      end
    elseif act == 2 then
      local p = gg.prompt({ "Nhập tên mới:" }, { target.name }, { "text" })
      if p then
        local newName = trim(p[1])
        if newName == "" then
          gg.toast("Tên combo không được để trống.")
        else
          local dup = findComboByName(newName)
          if dup and dup ~= pick then
            gg.toast("Đã có combo trùng tên: " .. newName)
          else
            local oldName = target.name
            target.name = newName
            if persistSavedCombos() then
              gg.toast("Đã đổi tên thành: " .. newName)
            else
              target.name = oldName
            end
          end
        end
      end
    elseif act == 3 then
      local ok = gg.alert("Xóa combo \"" .. target.name .. "\"?", "Xóa", "Hủy")
      if ok == 1 then
        local removed = target
        table.remove(savedCombos, pick)
        if persistSavedCombos() then
          gg.toast("Đã xóa combo: " .. removed.name)
        else
          table.insert(savedCombos, pick, removed)
        end
      end
    end
  end
end

local function menuCombos()
  while true do
    syncFromMemory(false)
    local items = {}
    for i, p in ipairs(BUILTIN_PRESETS) do
      local prefix = matchesPreset(p.cfg) and "[Đang dùng] " or ("[Mẫu " .. i .. "] ")
      items[#items + 1] = prefix .. p.label
    end
    for i, c in ipairs(savedCombos) do
      local prefix = matchesPreset(c) and "[Đang dùng] " or ("[Lưu " .. i .. "] ")
      items[#items + 1] = string.format("%s%s (%d mục)", prefix, c.name, countComboItems(c))
    end
    local idxSave = #items + 1
    items[idxSave] = "+ Lưu trạng thái hiện tại thành Combo"
    local idxManage = nil
    if #savedCombos > 0 then
      idxManage = #items + 1
      items[idxManage] = "Quản lý combo cá nhân (Ghi đè / Đổi tên / Xóa)"
    end
    local idxBack = #items + 1
    items[idxBack] = "Quay lại"

    local c = gg.choice(items, nil, "Combo nhanh & Cá nhân (" .. #savedCombos .. " đã lưu)")
    if not c then return "close" end
    if c == idxBack then return "back" end

    if c <= #BUILTIN_PRESETS then
      if applyPreset(BUILTIN_PRESETS[c].cfg) then return "close" end
    elseif c <= #BUILTIN_PRESETS + #savedCombos then
      if applyPreset(savedCombos[c - #BUILTIN_PRESETS]) then return "close" end
    elseif c == idxSave then
      local defName = "Combo " .. (#savedCombos + 1)
      local p = gg.prompt({ "Đặt tên cho combo (đang bật " .. countActive() .. " mục):" }, { defName }, { "text" })
      if p then
        local name = trim(p[1])
        if name == "" then
          gg.toast("Tên combo không được để trống.")
        else
          local dup = findComboByName(name)
          local okSave = true
          local prevEntry = nil
          if dup then
            local ov = gg.alert("Combo \"" .. name .. "\" đã tồn tại. Ghi đè?", "Ghi đè", "Hủy")
            if ov == 1 then
              prevEntry = savedCombos[dup]
              savedCombos[dup] = captureCurrentCombo(name)
            else
              okSave = false
            end
          else
            savedCombos[#savedCombos + 1] = captureCurrentCombo(name)
          end
          if okSave then
            if persistSavedCombos() then
              gg.toast("Đã lưu combo: " .. name)
            elseif dup then
              savedCombos[dup] = prevEntry
            else
              table.remove(savedCombos)
            end
          end
        end
      end
    elseif idxManage and c == idxManage then
      manageSavedCombos()
    end
  end
end

local function menuActiveAndRestore()
  while true do
    syncFromMemory(false)
    local active = countActive()
    local gp = countActiveGameplay()
    local freezes = countScriptFreezes()

    local items = {
      "Xem chi tiết danh sách đang bật (" .. active .. " mục)",
      "Tắt hết Gameplay - Giữ Ẩn dấu vết (" .. gp .. " mục)",
      "Khôi phục mặc định & Dọn freeze (Toàn bảng)",
    }
    local idxClearFreeze = nil
    if freezes > 0 then
      idxClearFreeze = #items + 1
      items[idxClearFreeze] = "Chỉ dọn danh sách Freeze (" .. freezes .. " mục)"
    end
    local idxBack = #items + 1
    items[idxBack] = "Quay lại"

    local title = string.format("Đang bật & Khôi phục | %d mục | Freeze: %d | %s", active, freezes, formatStealthTag())
    local c = gg.choice(items, nil, title)
    if not c then return "close" end
    if c == idxBack then return "back" end

    if c == 1 then
      local msg = string.format(
        "=== ĐANG BẬT (%d mục | Gameplay: %d) ===\n%s\n\nẨn dấu vết: %s\nFreeze của script: %d mục",
        active, gp, formatActiveSummary(), formatStealthDetail(), freezes
      )
      gg.alert(msg)
    elseif c == 2 then
      disableGameplayOnly()
    elseif c == 3 then
      if restoreAll() then
        gg.toast("Đã khôi phục mặc định & dọn sạch.")
      end
    elseif idxClearFreeze and c == idxClearFreeze then
      clearScriptFreezes()
      gg.toast("Đã dọn danh sách freeze " .. FREEZE_TAG .. ".")
    end
  end
end

local function menuRamScan()
  syncFromMemory(false)
  local tChoice = gg.choice({
    "Quét Dword (Số nguyên)",
    "Quét Float (Số thập phân)",
    "Quét Xor (Theo địa chỉ / Biểu thức GG)",
    "Quay lại",
  }, nil, "Quét giá trị RAM | " .. formatStealthTag())
  if not tChoice then return "close" end
  if tChoice == 4 then return "back" end

  if not ensureStealthBeforeEnable("quét/sửa giá trị RAM") then
    return "back"
  end

  local tMap = { gg.TYPE_DWORD, gg.TYPE_FLOAT, gg.TYPE_XOR }
  local tNames = { "Dword", "Float", "Xor" }
  local valType = tMap[tChoice]
  local valName = tNames[tChoice]
  local isXor = (tChoice == 3)
  local inputType = isXor and "text" or "number"

  gg.clearResults()
  gg.setRanges(gg.REGION_ANONYMOUS)

  local firstLabel = isXor
    and "Nhập biểu thức Xor GG (vd: 100 hoặc 100X4; không dùng cho ObscuredInt khóa động):"
    or "Nhập giá trị hiện tại:"
  local p1 = gg.prompt({ firstLabel, "Giữ cố định (Freeze)?" }, { "", false }, { inputType, "checkbox" })
  if not p1 then return "back" end
  local firstQuery = trim(p1[1])
  if firstQuery == "" then return "back" end
  local freezeAfter = p1[2]

  gg.searchNumber(firstQuery, valType)
  local cnt = gg.getResultsCount()
  if cnt == 0 then
    gg.toast("Không tìm thấy kết quả.")
    return "back"
  end

  while cnt > 10 do
    gg.toast("Có " .. cnt .. " kết quả. Đổi giá trị trong game rồi bấm icon GG.")
    gg.setVisible(false)
    while not gg.isVisible(true) do gg.sleep(150) end
    gg.setVisible(false)

    local p2 = gg.prompt({ "Lọc tiếp (" .. cnt .. " kết quả) - Giá trị mới (để trống = sửa luôn):" }, { "" }, { inputType })
    if not p2 then
      gg.clearResults()
      return "close"
    end
    local nextQuery = trim(p2[1])
    if nextQuery == "" then break end
    gg.refineNumber(nextQuery, valType)
    cnt = gg.getResultsCount()
    if cnt == 0 then
      gg.toast("Hết kết quả sau khi lọc.")
      gg.clearResults()
      return "close"
    end
  end

  local limit = math.min(cnt, 100)
  if cnt > 20 then
    local cf = gg.alert(
      "Còn " .. cnt .. " địa chỉ (chỉ sửa tối đa " .. limit .. " đầu).\nGhi quá nhiều địa chỉ cùng lúc có thể gây văng game.",
      "Vẫn sửa", "Hủy"
    )
    if cf ~= 1 then
      gg.clearResults()
      return "close"
    end
  end

  local promptTitle = cnt > limit
    and ("Có " .. cnt .. " địa chỉ (giới hạn sửa " .. limit .. " đầu). Nhập giá trị mới:")
    or ("Tìm thấy " .. cnt .. " địa chỉ. Nhập giá trị mới:")
  local p3 = gg.prompt({ promptTitle }, { "99999" }, { inputType })
  if not p3 then
    gg.clearResults()
    return "close"
  end
  local newVal = trim(p3[1])
  if newVal == "" then
    gg.clearResults()
    return "close"
  end

  local res = gg.getResults(limit)
  for _, v in ipairs(res) do
    v.value = newVal
    v.freeze = freezeAfter
    v.freezeType = gg.FREEZE_NORMAL
    v.name = FREEZE_TAG .. " " .. valName
  end
  gg.setValues(res)
  if freezeAfter then
    gg.addListItems(res)
    for _, v in ipairs(res) do
      frozenItems[#frozenItems + 1] = v
    end
  end
  gg.toast("Đã sửa " .. #res .. " địa chỉ.")
  gg.clearResults()
  return "close"
end

local function checkStatus()
  local info = getTargetInfoSafe()
  local pid = ensureSession()
  local il2Base = getIl2cppBase(true)
  syncFromMemory(true)

  local verStr = "N/A"
  local warnStr = ""
  if info then
    verStr = string.format("%s (%s)", tostring(info.versionName or "?"), tostring(info.versionCode or "?"))
    if info.versionCode and tonumber(info.versionCode) ~= EXPECTED_VERSION_CODE then
      warnStr = "\nCẢNH BÁO: Script dành cho build " .. TARGET_BUILD .. "!"
    end
  end

  local active = countActive()
  local detailBlock = active > 0 and ("\n\n" .. formatActiveSummary()) or ""
  local msg = string.format(
    "Build mục tiêu: %s\nGame hiện tại:  %s\nPID:            %s\nlibil2cpp:      %s\nẨn dấu vết:     %s\nĐang bật:       %d mục (Gameplay: %d)\nCombo lưu:      %d | Freeze: %d%s%s",
    TARGET_BUILD,
    verStr,
    pid and tostring(pid) or "N/A",
    il2Base and ("OK (" .. fmtBase(il2Base) .. ")") or "CHƯA TÌM THẤY",
    formatStealthDetail(),
    active, countActiveGameplay(), #savedCombos, countScriptFreezes(),
    warnStr,
    detailBlock
  )
  gg.alert(msg)
end

local function menuToolsAndSystem()
  while true do
    syncFromMemory(false)
    local c = gg.choice({
      "Quét giá trị RAM (Dword / Float / Xor)",
      "Kiểm tra kết nối bộ nhớ & Build",
      "Đồng bộ lại trạng thái từ RAM",
      "Quay lại",
    }, nil, "Công cụ & Hệ thống | " .. formatStealthTag())
    if not c then return "close" end
    if c == 4 then return "back" end

    if c == 1 then
      if menuRamScan() == "close" then return "close" end
    elseif c == 2 then
      checkStatus()
    elseif c == 3 then
      local base = getIl2cppBase(true)
      syncFromMemory(true)
      if base then
        gg.toast("Đã đồng bộ (" .. fmtBase(base) .. ") - Đang bật: " .. countActive() .. " mục.")
      else
        gg.toast("Chưa tìm thấy libil2cpp.so khớp build " .. TARGET_BUILD .. ".")
      end
    end
  end
end

local function warnBuildMismatchOnStart()
  local info = getTargetInfoSafe()
  if info and info.versionCode and tonumber(info.versionCode) ~= EXPECTED_VERSION_CODE then
    gg.alert(string.format(
      "CẢNH BÁO SAI BUILD!\nScript v4.6.1 chỉ dành cho %s.\nGame đang gắn: %s (%s)\nKhông nên bật patch để tránh crash.",
      TARGET_BUILD, tostring(info.versionName or "?"), tostring(info.versionCode)
    ))
  end
end

local function mainMenu()
  local total = #ORDER + #TIER_ORDER
  while true do
    syncFromMemory(false)
    local active = countActive()
    local freezes = countScriptFreezes()
    local activeLabel = freezes > 0
      and string.format("(%d mục | %d freeze)", active, freezes)
      or string.format("(%d mục)", active)

    local gStealth  = MENU_GROUPS[1]
    local gCombat   = MENU_GROUPS[2]
    local gWeapon   = MENU_GROUPS[3]
    local gSurvival = MENU_GROUPS[4]
    local gFarm     = MENU_GROUPS[5]

    local title = string.format("Menu v4.6.1 [%s] | %d/%d | %s", TARGET_BUILD, active, total, formatStealthTag())
    local c = gg.choice({
      "1. Combo nhanh & Cá nhân (" .. #savedCombos .. " đã lưu)",
      "2. " .. gStealth.title .. " [" .. formatStealthBracket() .. "]",
      string.format("3. %s (%d/%d)", gCombat.title, countGroupActive(gCombat), #gCombat.items),
      string.format("4. %s (%d/%d)", gWeapon.title, countGroupActive(gWeapon), #gWeapon.items),
      string.format("5. %s (%d/%d)", gSurvival.title, countGroupActive(gSurvival), #gSurvival.items),
      string.format("6. %s (%d/%d)", gFarm.title, countGroupActive(gFarm), #gFarm.items),
      "7. Đang bật & Khôi phục " .. activeLabel,
      "8. Công cụ & Hệ thống (Quét RAM / Kiểm tra)",
      "9. Thoát script (Khôi phục sạch)",
    }, nil, title)

    if not c then return end

    local nav = "back"
    if c == 1 then
      nav = menuCombos()
    elseif c >= 2 and c <= 6 then
      nav = menuGroup(MENU_GROUPS[c - 1])
    elseif c == 7 then
      nav = menuActiveAndRestore()
    elseif c == 8 then
      nav = menuToolsAndSystem()
    elseif c == 9 then
      local ask = gg.alert(
        "Khôi phục toàn bộ bộ nhớ về mặc định, dọn freeze và đóng script v4.6.1?",
        "Khôi phục & Thoát", "Hủy"
      )
      if ask == 1 then
        if restoreAll() then
          gg.setVisible(true)
          gg.toast("Đã dọn sạch & đóng menu.")
          os.exit()
        else
          local forceExit = gg.alert(
            "Khôi phục bộ nhớ chưa hoàn tất.\nBạn vẫn muốn đóng script (giữ nguyên trạng thái RAM hiện tại)?",
            "Vẫn thoát", "Quay lại menu"
          )
          if forceExit == 1 then
            gg.setVisible(true)
            os.exit()
          end
        end
      end
    end

    if nav == "close" then return end
  end
end

loadSavedCombos()
warnBuildMismatchOnStart()
syncFromMemory(true)
gg.setVisible(false)
gg.toast("Menu v4.6.1 [" .. TARGET_BUILD .. "] sẵn sàng (" .. #savedCombos .. " combo) - Bấm icon GG để mở.")
while true do
  if gg.isVisible(true) then
    gg.setVisible(false)
    mainMenu()
  end
  gg.sleep(150)
end
