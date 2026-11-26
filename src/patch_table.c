#include "build_config.h"
#include "strutil.h"

// Auto-verified 1:1 port of ver4.6.1.lua patch table for com.dxx.firenow v5.4.1 (1670).

const uint32_t g_sig1_words[FNP_SIG1_COUNT] = { 0xBD410800U, 0xD65F03C0U, 0xBD010800U, 0xD65F03C0U };
const uint32_t g_sig2_words[FNP_SIG2_COUNT] = { 0x52800561U, 0x17FFFF6FU };

static const uint32_t s_orig_00[] = { 0xF81E0FFEU, 0xA9014FF4U };
static const uint32_t s_orig_01[] = { 0xF81E0FFEU };
static const uint32_t s_orig_02[] = { 0xF81E0FFEU };
static const uint32_t s_orig_03[] = { 0xA9BE57FEU };
static const uint32_t s_orig_04[] = { 0xA9BE57FEU };
static const uint32_t s_orig_05[] = { 0xF81C0FFEU };
static const uint32_t s_orig_06[] = { 0xF81C0FFEU, 0xA9015FF8U };
static const uint32_t s_orig_07[] = { 0xA9BE57FEU };
static const uint32_t s_orig_08[] = { 0xA9BF4FFEU };
static const uint32_t s_orig_09[] = { 0xA9BE57FEU };
static const uint32_t s_orig_10[] = { 0xF81F0FFEU, 0x39449409U };
static const uint32_t s_orig_11[] = { 0x95E12C20U };
static const uint32_t s_orig_12[] = { 0x95E127D2U };
static const uint32_t s_orig_13[] = { 0xFC1E0FE8U, 0xF90007FEU };
static const uint32_t s_orig_14[] = { 0xA9BE57FEU, 0xA9014FF4U };
static const uint32_t s_orig_15[] = { 0xD10103FFU, 0xF9001BFEU };
static const uint32_t s_orig_16[] = { 0xD10243FFU };
static const uint32_t s_orig_17[] = { 0x9405982EU };
static const uint32_t s_orig_18[] = { 0x97BE162EU };
static const uint32_t s_orig_19[] = { 0x97BE1624U };
static const uint32_t s_orig_20[] = { 0x1E203900U };
static const uint32_t s_orig_21[] = { 0xF81D0FFEU, 0xA90157F6U };
static const uint32_t s_orig_22[] = { 0x97BE27C3U };
static const uint32_t s_orig_23[] = { 0x97BE27BDU };
static const uint32_t s_orig_24[] = { 0x51000408U };
static const uint32_t s_orig_25[] = { 0xF81D0FFEU, 0xA90157F6U };
static const uint32_t s_orig_26[] = { 0x9404C2E7U };
static const uint32_t s_orig_27[] = { 0x1E229001U };
static const uint32_t s_orig_28[] = { 0x360000C0U };
static const uint32_t s_orig_29[] = { 0x1E204D00U };
static const uint32_t s_orig_30[] = { 0x4EA81D00U };
static const uint32_t s_orig_31[] = { 0x1E200900U };
static const uint32_t s_orig_32[] = { 0xD10143FFU };
static const uint32_t s_orig_33[] = { 0xF81F0FFEU, 0xF9402408U };
static const uint32_t s_orig_34[] = { 0xF81F0FFEU, 0xF8454008U };
static const uint32_t s_orig_35[] = { 0xA9460408U, 0xAA1F03E2U };
static const uint32_t s_orig_36[] = { 0xF81F0FFEU, 0xA94A8408U };
static const uint32_t s_orig_37[] = { 0x2A1403E1U };
static const uint32_t s_orig_38[] = { 0xA9BF4FFEU };
static const uint32_t s_orig_39[] = { 0xA9BF4FFEU };
static const uint32_t s_orig_40[] = { 0x940222E0U };
static const uint32_t s_orig_41[] = { 0x6DBD23E9U };
static const uint32_t s_orig_42[] = { 0xD10383FFU };
static const uint32_t s_orig_43[] = { 0x6DBC2BEBU };
static const uint32_t s_orig_44[] = { 0xD10303FFU };
static const uint32_t s_orig_45[] = { 0xD10283FFU };
static const uint32_t s_orig_46[] = { 0x29412022U };
static const uint32_t s_orig_47[] = { 0xD10483FFU };
static const uint32_t s_orig_48[] = { 0xD103C3FFU };
static const uint32_t s_orig_49[] = { 0xD10383FFU };
static const uint32_t s_orig_50[] = { 0xFC1C0FE8U };
static const uint32_t s_orig_51[] = { 0xD10443FFU };
static const uint32_t s_orig_52[] = { 0xD100C3FFU };
static const uint32_t s_orig_53[] = { 0x12864008U };
static const uint32_t s_orig_54[] = { 0xFC1D0FE8U };
static const uint32_t s_orig_55[] = { 0x1E204D00U };
static const uint32_t s_orig_56[] = { 0xAA1503E0U, 0xAA1F03E1U, 0x9401BA1DU };
static const uint32_t s_orig_57[] = { 0xAA1503E0U, 0xAA1F03E1U };
static const uint32_t s_orig_58[] = { 0x9401BFC8U };
static const uint32_t s_orig_59[] = { 0x9401BFCBU };
static const uint32_t s_orig_60[] = { 0xAA1503E0U, 0xAA1F03E1U };
static const uint32_t s_orig_61[] = { 0x9401B59DU };
static const uint32_t s_orig_62[] = { 0xAA1503E0U, 0xAA1F03E1U };
static const uint32_t s_orig_63[] = { 0x9401B597U };
static const uint32_t s_orig_64[] = { 0x9401C004U };
static const uint32_t s_orig_65[] = { 0x9401B9F4U };
static const uint32_t s_orig_66[] = { 0x9401BF65U };
static const uint32_t s_orig_67[] = { 0x1E204D00U };
static const uint32_t s_orig_68[] = { 0x1E210800U };
static const uint32_t s_orig_69[] = { 0xFC1E0FE8U };
static const uint32_t s_orig_70[] = { 0x52800021U, 0x17FFFFC3U };
static const uint32_t s_orig_71[] = { 0x52800541U, 0x17FFFF71U };
static const uint32_t s_orig_72[] = { 0x52800601U, 0x17FFFF65U };
static const uint32_t s_orig_73[] = { 0x52800661U, 0x17FFFF5FU };
static const uint32_t s_orig_74[] = { 0x52800A01U, 0x17FFFF25U };
static const uint32_t s_orig_75[] = { 0x97FFFB45U };
static const uint32_t s_orig_76[] = { 0x6DBC2BEBU, 0x6D0123E9U };
static const uint32_t s_orig_77[] = { 0x97FFFA09U };
static const uint32_t s_orig_78[] = { 0x97FFF9AEU };
static const uint32_t s_orig_79[] = { 0x97FFF916U };
static const uint32_t s_orig_80[] = { 0x97FFF912U };
static const uint32_t s_orig_81[] = { 0x97FFF8CFU };
static const uint32_t s_orig_82[] = { 0x97FFF8AAU };
static const uint32_t s_orig_83[] = { 0x9003F416U, 0xB003A8F5U, 0x3945B6C8U, 0xF941A6B5U, 0x2A0103F4U, 0xAA0003F3U, 0x370000C8U, 0xB003A8E0U, 0xF941A400U, 0x97B485DBU, 0x52800028U, 0x3905B6C8U, 0xF94002A0U, 0xB9401E75U };
static const uint32_t s_orig_84[] = { 0x9003A8E8U, 0xF941A508U, 0xF9400100U, 0xB940E008U, 0x35000048U, 0x97B4823CU, 0x2A1403E0U, 0xAA1603E1U, 0x2A1503E2U };
static const uint32_t s_orig_85[] = { 0xD10143FFU };
static const uint32_t s_orig_86[] = { 0xA9BD5FFEU };
static const uint32_t s_leg_00[] = { 0xF81E0FFEU };
static const uint32_t s_leg_01[] = { 0xA9BE57FEU, 0xA9014FF4U };

const OrigEntry g_static_orig[FNP_STATIC_ORIG_COUNT] = {
    { 0x06364028ULL, s_orig_00, 2U, true, false },
    { 0x0636D594ULL, s_orig_01, 1U, true, false },
    { 0x0636D5FCULL, s_orig_02, 1U, true, false },
    { 0x0636DE98ULL, s_orig_03, 1U, true, false },
    { 0x0636E7E8ULL, s_orig_04, 1U, true, false },
    { 0x0636E98CULL, s_orig_05, 1U, true, false },
    { 0x0636EB64ULL, s_orig_06, 2U, true, false },
    { 0x063707D0ULL, s_orig_07, 1U, true, false },
    { 0x0637087CULL, s_orig_08, 1U, true, false },
    { 0x06374EACULL, s_orig_09, 1U, true, false },
    { 0x06375268ULL, s_orig_10, 2U, true, false },
    { 0x066AD760ULL, s_orig_11, 1U, false, false },
    { 0x066AE898ULL, s_orig_12, 1U, false, false },
    { 0x067F7DD8ULL, s_orig_13, 2U, false, false },
    { 0x072A3300ULL, s_orig_14, 2U, false, false },
    { 0x072D2DC4ULL, s_orig_15, 2U, true, false },
    { 0x072D3190ULL, s_orig_16, 1U, true, false },
    { 0x073BE1E8ULL, s_orig_17, 1U, false, false },
    { 0x073CAFF8ULL, s_orig_18, 1U, false, false },
    { 0x073CB020ULL, s_orig_19, 1U, false, false },
    { 0x073CB04CULL, s_orig_20, 1U, false, false },
    { 0x073CDC3CULL, s_orig_21, 2U, false, false },
    { 0x073D66ECULL, s_orig_22, 1U, false, false },
    { 0x073D6704ULL, s_orig_23, 1U, false, false },
    { 0x073D6750ULL, s_orig_24, 1U, false, false },
    { 0x073DECCCULL, s_orig_25, 2U, false, false },
    { 0x073F3734ULL, s_orig_26, 1U, false, false },
    { 0x073F3780ULL, s_orig_27, 1U, false, false },
    { 0x073F8908ULL, s_orig_28, 1U, false, false },
    { 0x074040FCULL, s_orig_29, 1U, false, false },
    { 0x0740410CULL, s_orig_30, 1U, false, false },
    { 0x07404A28ULL, s_orig_31, 1U, false, false },
    { 0x0740631CULL, s_orig_32, 1U, false, false },
    { 0x07408C70ULL, s_orig_33, 2U, false, false },
    { 0x07408CECULL, s_orig_34, 2U, false, false },
    { 0x07408D68ULL, s_orig_35, 2U, false, false },
    { 0x07408EF8ULL, s_orig_36, 2U, false, false },
    { 0x07493D9CULL, s_orig_37, 1U, false, false },
    { 0x0749B720ULL, s_orig_38, 1U, true, false },
    { 0x0749B748ULL, s_orig_39, 1U, true, false },
    { 0x0749B858ULL, s_orig_40, 1U, true, false },
    { 0x0749B918ULL, s_orig_41, 1U, true, false },
    { 0x0749B9E0ULL, s_orig_42, 1U, true, false },
    { 0x0749BBF4ULL, s_orig_43, 1U, true, false },
    { 0x074A04D0ULL, s_orig_44, 1U, true, false },
    { 0x074A0A28ULL, s_orig_45, 1U, true, false },
    { 0x074A1010ULL, s_orig_46, 1U, true, false },
    { 0x074A1BFCULL, s_orig_47, 1U, true, false },
    { 0x074A216CULL, s_orig_48, 1U, true, false },
    { 0x074A2800ULL, s_orig_49, 1U, true, false },
    { 0x074A2E0CULL, s_orig_50, 1U, true, false },
    { 0x074A30A0ULL, s_orig_51, 1U, true, false },
    { 0x074A3584ULL, s_orig_52, 1U, true, false },
    { 0x074A3690ULL, s_orig_53, 1U, true, false },
    { 0x074A36C8ULL, s_orig_54, 1U, true, false },
    { 0x074B6C6CULL, s_orig_55, 1U, false, false },
    { 0x074B6C74ULL, s_orig_56, 3U, false, false },
    { 0x074B6C80ULL, s_orig_57, 2U, false, false },
    { 0x074B6C8CULL, s_orig_58, 1U, false, false },
    { 0x074B6C9CULL, s_orig_59, 1U, false, false },
    { 0x074B6CA0ULL, s_orig_60, 2U, false, false },
    { 0x074B6CACULL, s_orig_61, 1U, false, false },
    { 0x074B6CC0ULL, s_orig_62, 2U, false, false },
    { 0x074B6CCCULL, s_orig_63, 1U, false, false },
    { 0x074B6CDCULL, s_orig_64, 1U, false, false },
    { 0x074B6DB0ULL, s_orig_65, 1U, false, false },
    { 0x074B6DC0ULL, s_orig_66, 1U, false, false },
    { 0x074B6EA0ULL, s_orig_67, 1U, false, false },
    { 0x074B6ED0ULL, s_orig_68, 1U, false, false },
    { 0x074E0FACULL, s_orig_69, 1U, true, false },
    { 0x07524290ULL, s_orig_70, 2U, false, false },
    { 0x075243D8ULL, s_orig_71, 2U, false, false },
    { 0x07524408ULL, s_orig_72, 2U, false, false },
    { 0x07524420ULL, s_orig_73, 2U, false, false },
    { 0x07524508ULL, s_orig_74, 2U, false, false },
    { 0x0752548CULL, s_orig_75, 1U, false, false },
    { 0x075256DCULL, s_orig_76, 2U, false, false },
    { 0x0752597CULL, s_orig_77, 1U, false, false },
    { 0x07525AE8ULL, s_orig_78, 1U, false, false },
    { 0x07525D48ULL, s_orig_79, 1U, false, false },
    { 0x07525D58ULL, s_orig_80, 1U, false, false },
    { 0x07525E64ULL, s_orig_81, 1U, false, false },
    { 0x07525EF8ULL, s_orig_82, 1U, false, false },
    { 0x075A3568ULL, s_orig_83, 14U, false, false },
    { 0x075A4528ULL, s_orig_84, 9U, false, false },
    { 0x0784B704ULL, s_orig_85, 1U, true, false },
    { 0x0784B890ULL, s_orig_86, 1U, true, false },
};

const OrigEntry g_legacy_orig[FNP_LEGACY_ORIG_COUNT] = {
    { 0x074A1BC8ULL, s_leg_00, 1U, true, true },
    { 0x074D2308ULL, s_leg_01, 2U, false, true },
};

static const uint32_t s_tg_0_0[] = { 0x52800000U, 0xD65F03C0U };
static const uint32_t s_tg_0_1[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_2[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_3[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_4[] = { 0x52800000U, 0xD65F03C0U };
static const uint32_t s_tg_0_5[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_6[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_7[] = { 0x52800000U, 0xD65F03C0U };
static const uint32_t s_tg_0_8[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_9[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_10[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_11[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_12[] = { 0x52800000U, 0xD65F03C0U };
static const uint32_t s_tg_0_13[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_14[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_15[] = { 0x1E2E1000U };
static const uint32_t s_tg_0_16[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_17[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_18[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_19[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_20[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_21[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_22[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_23[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_24[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_25[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_26[] = { 0xD65F03C0U };
static const uint32_t s_tg_0_27[] = { 0xD65F03C0U };
static const PatchTarget s_tg_targets_0[] = {
    { 0x06364028ULL, s_tg_0_0, 2U },
    { 0x0636DE98ULL, s_tg_0_1, 1U },
    { 0x0636E7E8ULL, s_tg_0_2, 1U },
    { 0x0636E98CULL, s_tg_0_3, 1U },
    { 0x0636EB64ULL, s_tg_0_4, 2U },
    { 0x0637087CULL, s_tg_0_5, 1U },
    { 0x063707D0ULL, s_tg_0_6, 1U },
    { 0x06375268ULL, s_tg_0_7, 2U },
    { 0x06374EACULL, s_tg_0_8, 1U },
    { 0x0636D594ULL, s_tg_0_9, 1U },
    { 0x0636D5FCULL, s_tg_0_10, 1U },
    { 0x072D3190ULL, s_tg_0_11, 1U },
    { 0x072D2DC4ULL, s_tg_0_12, 2U },
    { 0x0749B720ULL, s_tg_0_13, 1U },
    { 0x0749B748ULL, s_tg_0_14, 1U },
    { 0x0749B858ULL, s_tg_0_15, 1U },
    { 0x0749B918ULL, s_tg_0_16, 1U },
    { 0x0749B9E0ULL, s_tg_0_17, 1U },
    { 0x0749BBF4ULL, s_tg_0_18, 1U },
    { 0x074A1BFCULL, s_tg_0_19, 1U },
    { 0x074A216CULL, s_tg_0_20, 1U },
    { 0x074A2800ULL, s_tg_0_21, 1U },
    { 0x074A2E0CULL, s_tg_0_22, 1U },
    { 0x074A04D0ULL, s_tg_0_23, 1U },
    { 0x074A36C8ULL, s_tg_0_24, 1U },
    { 0x074A30A0ULL, s_tg_0_25, 1U },
    { 0x0784B890ULL, s_tg_0_26, 1U },
    { 0x0784B704ULL, s_tg_0_27, 1U },
};
static const uint32_t s_tg_1_0[] = { 0xD65F03C0U };
static const uint32_t s_tg_1_1[] = { 0xD65F03C0U };
static const uint32_t s_tg_1_2[] = { 0xD65F03C0U };
static const uint32_t s_tg_1_3[] = { 0xD65F03C0U };
static const PatchTarget s_tg_targets_1[] = {
    { 0x074A0A28ULL, s_tg_1_0, 1U },
    { 0x074A1010ULL, s_tg_1_1, 1U },
    { 0x074A3584ULL, s_tg_1_2, 1U },
    { 0x074A3690ULL, s_tg_1_3, 1U },
};
static const uint32_t s_tg_2_0[] = { 0xD65F03C0U };
static const PatchTarget s_tg_targets_2[] = {
    { 0x074E0FACULL, s_tg_2_0, 1U },
};
static const uint32_t s_tg_3_0[] = { 0xD503201FU };
static const uint32_t s_tg_3_1[] = { 0x52800020U, 0xD65F03C0U };
static const PatchTarget s_tg_targets_3[] = {
    { 0x073F8908ULL, s_tg_3_0, 1U },
    { 0x07408EF8ULL, s_tg_3_1, 2U },
};
static const uint32_t s_tg_4_0[] = { 0xD65F03C0U };
static const PatchTarget s_tg_targets_4[] = {
    { 0x0740631CULL, s_tg_4_0, 1U },
};
static const uint32_t s_tg_5_0[] = { 0x52A85908U, 0x1E270101U };
static const uint32_t s_tg_5_1[] = { 0x1E204020U };
static const uint32_t s_tg_5_2[] = { 0x52800020U, 0xD65F03C0U };
static const PatchTarget s_tg_targets_5[] = {
    { 0x074B6C80ULL, s_tg_5_0, 2U },
    { 0x074B6C8CULL, s_tg_5_1, 1U },
    { 0x07408D68ULL, s_tg_5_2, 2U },
};
static const uint32_t s_tg_6_0[] = { 0x52A85908U, 0x1E270101U };
static const uint32_t s_tg_6_1[] = { 0x1E204020U };
static const PatchTarget s_tg_targets_6[] = {
    { 0x074B6CA0ULL, s_tg_6_0, 2U },
    { 0x074B6CACULL, s_tg_6_1, 1U },
};
static const uint32_t s_tg_7_0[] = { 0x1E27F000U };
static const PatchTarget s_tg_targets_7[] = {
    { 0x074B6CDCULL, s_tg_7_0, 1U },
};
static const uint32_t s_tg_8_0[] = { 0x52A85908U, 0x1E270101U };
static const uint32_t s_tg_8_1[] = { 0x1E204020U };
static const uint32_t s_tg_8_2[] = { 0x52800020U, 0xD65F03C0U };
static const uint32_t s_tg_8_3[] = { 0x52800020U, 0xD65F03C0U };
static const PatchTarget s_tg_targets_8[] = {
    { 0x074B6CC0ULL, s_tg_8_0, 2U },
    { 0x074B6CCCULL, s_tg_8_1, 1U },
    { 0x07408C70ULL, s_tg_8_2, 2U },
    { 0x07408CECULL, s_tg_8_3, 2U },
};
static const uint32_t s_tg_9_0[] = { 0x1E2703E0U };
static const PatchTarget s_tg_targets_9[] = {
    { 0x0752548CULL, s_tg_9_0, 1U },
};
static const uint32_t s_tg_10_0[] = { 0x1E27F000U };
static const PatchTarget s_tg_targets_10[] = {
    { 0x074B6DC0ULL, s_tg_10_0, 1U },
};
static const uint32_t s_tg_11_0[] = { 0x1E2C1000U };
static const uint32_t s_tg_11_1[] = { 0x1E2C1000U };
static const uint32_t s_tg_11_2[] = { 0x1E283900U };
static const PatchTarget s_tg_targets_11[] = {
    { 0x073CAFF8ULL, s_tg_11_0, 1U },
    { 0x073CB020ULL, s_tg_11_1, 1U },
    { 0x073CB04CULL, s_tg_11_2, 1U },
};
static const uint32_t s_tg_12_0[] = { 0x52800120U, 0xD65F03C0U };
static const uint32_t s_tg_12_1[] = { 0xD503201FU };
static const uint32_t s_tg_12_2[] = { 0xD503201FU };
static const uint32_t s_tg_12_3[] = { 0x2A0003E8U };
static const PatchTarget s_tg_targets_12[] = {
    { 0x073CDC3CULL, s_tg_12_0, 2U },
    { 0x073D66ECULL, s_tg_12_1, 1U },
    { 0x073D6704ULL, s_tg_12_2, 1U },
    { 0x073D6750ULL, s_tg_12_3, 1U },
};
static const uint32_t s_tg_13_0[] = { 0x1E2A1000U };
static const PatchTarget s_tg_targets_13[] = {
    { 0x074B6ED0ULL, s_tg_13_0, 1U },
};
static const uint32_t s_tg_14_0[] = { 0x1E2703E0U };
static const uint32_t s_tg_14_1[] = { 0x1E2703E0U };
static const PatchTarget s_tg_targets_14[] = {
    { 0x066AD760ULL, s_tg_14_0, 1U },
    { 0x066AE898ULL, s_tg_14_1, 1U },
};
static const uint32_t s_tg_15_0[] = { 0x1E2DF000U, 0xD65F03C0U };
static const PatchTarget s_tg_targets_15[] = {
    { 0x07524508ULL, s_tg_15_0, 2U },
};
static const uint32_t s_tg_16_0[] = { 0x1E27F000U };
static const PatchTarget s_tg_targets_16[] = {
    { 0x07525EF8ULL, s_tg_16_0, 1U },
};
static const uint32_t s_tg_17_0[] = { 0x1E27F000U };
static const PatchTarget s_tg_targets_17[] = {
    { 0x07525AE8ULL, s_tg_17_0, 1U },
};
static const uint32_t s_tg_18_0[] = { 0x52800020U, 0xD65F03C0U };
static const uint32_t s_tg_18_1[] = { 0xAA1603E0U, 0xAA1F03E1U, 0xAA1F03E2U, 0x94000258U, 0xAA1603E0U, 0xAA1F03E1U, 0xAA1F03E2U, 0x9400019BU, 0x1400002AU };
static const uint32_t s_tg_18_2[] = { 0xAA0003F3U, 0x52800028U, 0x3900C668U, 0xAA1F03E1U, 0xAA1F03E2U, 0x94000044U, 0xAA1303E0U, 0xAA1F03E1U, 0xAA1F03E2U, 0x94000015U, 0xA9424FF4U, 0xA94157F6U, 0xF84307FEU, 0xD65F03C0U };
static const PatchTarget s_tg_targets_18[] = {
    { 0x072A3300ULL, s_tg_18_0, 2U },
    { 0x075A4528ULL, s_tg_18_1, 9U },
    { 0x075A3568ULL, s_tg_18_2, 14U },
};

const ToggleFeature g_toggles[FNP_TOGGLE_COUNT] = {
    { "stealth", "Ẩn dấu vết & Chặn kiểm tra (28 điểm lõi)", "Ẩn dấu vết & Chặn kiểm tra (28 lõi)", true, s_tg_targets_0, 28U },
    { "stealthDeep", "Ẩn sâu log đạn & bắn (4đ - tắt nếu muốn giữ log hit)", "Chặn ghi log bắn/trúng đạn (4 điểm sâu)", true, s_tg_targets_1, 4U },
    { "stealthEscape", "Chặn EscapeChallenge.UpdateAntiCheat (1đ - giữ BossDuration=0)", "Chặn kiểm tra chế độ Escape (BossDur=0)", true, s_tg_targets_2, 1U },
    { "def", "Miễn sát thương (Tức thì)", "Bất tử / Miễn sát thương (Bật ăn ngay)", false, s_tg_targets_3, 2U },
    { "antiDebuff", "Miễn toàn bộ hiệu ứng xấu (Anti-Debuff)", "Miễn hiệu ứng xấu (độc, làm chậm...)", false, s_tg_targets_4, 1U },
    { "crit", "Tỷ lệ chí mạng 100% + Roll X2", "Chí mạng 100% (Roll lại X2)", false, s_tg_targets_5, 3U },
    { "superCrit", "Siêu chí mạng 100% (SuperCrit)", "Siêu chí mạng 100%", false, s_tg_targets_6, 2U },
    { "bossDmg", "Sát thương Boss & Tinh anh (32x)", "Sát thương Boss & Tinh anh (32x)", false, s_tg_targets_7, 1U },
    { "secKill", "Kết liễu ngay khi trúng đòn (100%)", "Kết liễu ngay khi trúng đòn (100%)", false, s_tg_targets_8, 4U },
    { "noEnemyShield", "Xóa khiên quái (EnemyShield = 0)", "Xóa khiên quái thường (Khiên = 0)", false, s_tg_targets_9, 1U },
    { "magnet", "Hút đồ phạm vi lớn (31m)", "Hút EXP & đồ phạm vi lớn (31m)", false, s_tg_targets_10, 1U },
    { "exp", "Tăng cấp nhanh (1 viên = 1 cấp - song song Nhân EXP)", "Lên cấp tức thì (1 viên EXP = 1 cấp)", false, s_tg_targets_11, 3U },
    { "freeRefresh", "Đổi kỹ năng vô hạn (Ẩn đếm S4)", "Làm mới chọn kỹ năng vô hạn (ẩn đếm)", false, s_tg_targets_12, 4U },
    { "smallHitbox", "Thu nhỏ Hitbox Hero (Bán kính 0.25m - Né đạn dễ)", "Thu nhỏ vùng trúng đạn Hero (0.25m)", false, s_tg_targets_13, 1U },
    { "freezeEnemy", "Đóng băng di chuyển quái ECS (Follow + Straight)", "Đóng băng quái thường (Boss vẫn đi)", false, s_tg_targets_14, 2U },
    { "fastPetRescue", "Cứu Pet ngã siêu nhanh (32x)", "Cứu Pet bị hạ siêu nhanh (~0.16s)", false, s_tg_targets_15, 1U },
    { "aoePierce", "Xuyên thấu AoE/Mono (31 lần, qua ToObscured)", "Chiêu AoE/Mono xuyên 31 mục tiêu", false, s_tg_targets_16, 1U },
    { "bulletPierce", "Xuyên thấu đạn ToBulletStats (31 lần - Drone/FireBomb/Durian)", "Đạn xuyên 31 mục tiêu (Drone/Bom/Sầu riêng)", false, s_tg_targets_17, 1U },
    { "skipAd", "Bỏ qua quảng cáo (Nhận thẳng)", "Bỏ qua quảng cáo (nhận thưởng ngay)", false, s_tg_targets_18, 3U },
};

const uint8_t g_stealth_on_order[3]  = { 0U, 1U, 2U };
const uint8_t g_stealth_off_order[3] = { 2U, 1U, 0U };

static const uint32_t s_tr_0_1_0[] = { 0x52A8F868U, 0x1E270100U, 0xD503201FU };
static const PatchTarget s_tr_targets_0_1[] = {
    { 0x074B6C74ULL, s_tr_0_1_0, 3U },
};
static const uint32_t s_tr_0_2_0[] = { 0x52A92E88U, 0x1E270100U, 0xD503201FU };
static const PatchTarget s_tr_targets_0_2[] = {
    { 0x074B6C74ULL, s_tr_0_2_0, 3U },
};
static const uint32_t s_tr_0_3_0[] = { 0x52A97008U, 0x1E270100U, 0xD503201FU };
static const PatchTarget s_tr_targets_0_3[] = {
    { 0x074B6C74ULL, s_tr_0_3_0, 3U },
};
static const uint32_t s_tr_0_4_0[] = { 0x52A91248U, 0x1E270100U, 0xD503201FU };
static const PatchTarget s_tr_targets_0_4[] = {
    { 0x074B6C74ULL, s_tr_0_4_0, 3U },
};
static const uint32_t s_tr_1_1_0[] = { 0x1E221000U };
static const PatchTarget s_tr_targets_1_1[] = {
    { 0x074B6C9CULL, s_tr_1_1_0, 1U },
};
static const uint32_t s_tr_1_2_0[] = { 0x1E261000U };
static const PatchTarget s_tr_targets_1_2[] = {
    { 0x074B6C9CULL, s_tr_1_2_0, 1U },
};
static const uint32_t s_tr_1_3_0[] = { 0x1E27F000U };
static const PatchTarget s_tr_targets_1_3[] = {
    { 0x074B6C9CULL, s_tr_1_3_0, 1U },
};
static const uint32_t s_tr_2_1_0[] = { 0x1E2A1000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_2_1[] = {
    { 0x067F7DD8ULL, s_tr_2_1_0, 2U },
};
static const uint32_t s_tr_2_2_0[] = { 0x1E281000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_2_2[] = {
    { 0x067F7DD8ULL, s_tr_2_2_0, 2U },
};
static const uint32_t s_tr_3_1_0[] = { 0x1E2E1000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_3_1[] = {
    { 0x075256DCULL, s_tr_3_1_0, 2U },
};
static const uint32_t s_tr_3_2_0[] = { 0x1E2C1000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_3_2[] = {
    { 0x075256DCULL, s_tr_3_2_0, 2U },
};
static const uint32_t s_tr_3_3_0[] = { 0x1E2A1000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_3_3[] = {
    { 0x075256DCULL, s_tr_3_3_0, 2U },
};
static const uint32_t s_tr_4_1_0[] = { 0x1E251000U };
static const uint32_t s_tr_4_1_1[] = { 0x1E251000U };
static const uint32_t s_tr_4_1_2[] = { 0x1E251000U };
static const uint32_t s_tr_4_1_3[] = { 0x1E251000U };
static const uint32_t s_tr_4_1_4[] = { 0x1E251000U };
static const uint32_t s_tr_4_1_5[] = { 0x1E251000U };
static const PatchTarget s_tr_targets_4_1[] = {
    { 0x07404A28ULL, s_tr_4_1_0, 1U },
    { 0x074040FCULL, s_tr_4_1_1, 1U },
    { 0x0740410CULL, s_tr_4_1_2, 1U },
    { 0x074B6EA0ULL, s_tr_4_1_3, 1U },
    { 0x074B6C6CULL, s_tr_4_1_4, 1U },
    { 0x074B6DB0ULL, s_tr_4_1_5, 1U },
};
static const uint32_t s_tr_4_2_0[] = { 0x1E261000U };
static const uint32_t s_tr_4_2_1[] = { 0x1E261000U };
static const uint32_t s_tr_4_2_2[] = { 0x1E261000U };
static const uint32_t s_tr_4_2_3[] = { 0x1E261000U };
static const uint32_t s_tr_4_2_4[] = { 0x1E261000U };
static const uint32_t s_tr_4_2_5[] = { 0x1E261000U };
static const PatchTarget s_tr_targets_4_2[] = {
    { 0x07404A28ULL, s_tr_4_2_0, 1U },
    { 0x074040FCULL, s_tr_4_2_1, 1U },
    { 0x0740410CULL, s_tr_4_2_2, 1U },
    { 0x074B6EA0ULL, s_tr_4_2_3, 1U },
    { 0x074B6C6CULL, s_tr_4_2_4, 1U },
    { 0x074B6DB0ULL, s_tr_4_2_5, 1U },
};
static const uint32_t s_tr_4_3_0[] = { 0x1E271000U };
static const uint32_t s_tr_4_3_1[] = { 0x1E271000U };
static const uint32_t s_tr_4_3_2[] = { 0x1E271000U };
static const uint32_t s_tr_4_3_3[] = { 0x1E271000U };
static const uint32_t s_tr_4_3_4[] = { 0x1E271000U };
static const uint32_t s_tr_4_3_5[] = { 0x1E271000U };
static const PatchTarget s_tr_targets_4_3[] = {
    { 0x07404A28ULL, s_tr_4_3_0, 1U },
    { 0x074040FCULL, s_tr_4_3_1, 1U },
    { 0x0740410CULL, s_tr_4_3_2, 1U },
    { 0x074B6EA0ULL, s_tr_4_3_3, 1U },
    { 0x074B6C6CULL, s_tr_4_3_4, 1U },
    { 0x074B6DB0ULL, s_tr_4_3_5, 1U },
};
static const uint32_t s_tr_5_1_0[] = { 0x1E261000U };
static const uint32_t s_tr_5_1_1[] = { 0x1E2E1001U };
static const PatchTarget s_tr_targets_5_1[] = {
    { 0x073F3734ULL, s_tr_5_1_0, 1U },
    { 0x073F3780ULL, s_tr_5_1_1, 1U },
};
static const uint32_t s_tr_5_2_0[] = { 0x1E27F000U };
static const uint32_t s_tr_5_2_1[] = { 0x1E2C1001U };
static const PatchTarget s_tr_targets_5_2[] = {
    { 0x073F3734ULL, s_tr_5_2_0, 1U },
    { 0x073F3780ULL, s_tr_5_2_1, 1U },
};
static const uint32_t s_tr_6_1_0[] = { 0x52800061U };
static const PatchTarget s_tr_targets_6_1[] = {
    { 0x07493D9CULL, s_tr_6_1_0, 1U },
};
static const uint32_t s_tr_6_2_0[] = { 0x528000A1U };
static const PatchTarget s_tr_targets_6_2[] = {
    { 0x07493D9CULL, s_tr_6_2_0, 1U },
};
static const uint32_t s_tr_7_1_0[] = { 0x52800020U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_7_1[] = {
    { 0x073DECCCULL, s_tr_7_1_0, 2U },
};
static const uint32_t s_tr_7_2_0[] = { 0x52800040U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_7_2[] = {
    { 0x073DECCCULL, s_tr_7_2_0, 2U },
};
static const uint32_t s_tr_7_3_0[] = { 0x52800080U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_7_3[] = {
    { 0x073DECCCULL, s_tr_7_3_0, 2U },
};
static const uint32_t s_tr_8_1_0[] = { 0x1E201000U };
static const PatchTarget s_tr_targets_8_1[] = {
    { 0x073BE1E8ULL, s_tr_8_1_0, 1U },
};
static const uint32_t s_tr_8_2_0[] = { 0x1E221000U };
static const PatchTarget s_tr_targets_8_2[] = {
    { 0x073BE1E8ULL, s_tr_8_2_0, 1U },
};
static const uint32_t s_tr_8_3_0[] = { 0x1E241000U };
static const PatchTarget s_tr_targets_8_3[] = {
    { 0x073BE1E8ULL, s_tr_8_3_0, 1U },
};
static const uint32_t s_tr_8_4_0[] = { 0x1E261000U };
static const PatchTarget s_tr_targets_8_4[] = {
    { 0x073BE1E8ULL, s_tr_8_4_0, 1U },
};
static const uint32_t s_tr_9_1_0[] = { 0x1E201000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_9_1[] = {
    { 0x07524290ULL, s_tr_9_1_0, 2U },
};
static const uint32_t s_tr_9_2_0[] = { 0x1E221000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_9_2[] = {
    { 0x07524290ULL, s_tr_9_2_0, 2U },
};
static const uint32_t s_tr_9_3_0[] = { 0x1E241000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_9_3[] = {
    { 0x07524290ULL, s_tr_9_3_0, 2U },
};
static const uint32_t s_tr_9_4_0[] = { 0x1E261000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_9_4[] = {
    { 0x07524290ULL, s_tr_9_4_0, 2U },
};
static const uint32_t s_tr_10_1_0[] = { 0x1E201000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_10_1[] = {
    { 0x075243D8ULL, s_tr_10_1_0, 2U },
};
static const uint32_t s_tr_10_2_0[] = { 0x1E221000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_10_2[] = {
    { 0x075243D8ULL, s_tr_10_2_0, 2U },
};
static const uint32_t s_tr_10_3_0[] = { 0x1E241000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_10_3[] = {
    { 0x075243D8ULL, s_tr_10_3_0, 2U },
};
static const uint32_t s_tr_11_1_0[] = { 0x1E201000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_11_1[] = {
    { 0x07524420ULL, s_tr_11_1_0, 2U },
};
static const uint32_t s_tr_11_2_0[] = { 0x1E221000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_11_2[] = {
    { 0x07524420ULL, s_tr_11_2_0, 2U },
};
static const uint32_t s_tr_11_3_0[] = { 0x1E241000U, 0xD65F03C0U };
static const PatchTarget s_tr_targets_11_3[] = {
    { 0x07524420ULL, s_tr_11_3_0, 2U },
};
static const uint32_t s_tr_12_1_0[] = { 0x1E201000U, 0xD65F03C0U };
static const uint32_t s_tr_12_1_1[] = { 0x1E201000U };
static const PatchTarget s_tr_targets_12_1[] = {
    { 0x07524408ULL, s_tr_12_1_0, 2U },
    { 0x07525D58ULL, s_tr_12_1_1, 1U },
};
static const uint32_t s_tr_12_2_0[] = { 0x1E221000U, 0xD65F03C0U };
static const uint32_t s_tr_12_2_1[] = { 0x1E221000U };
static const PatchTarget s_tr_targets_12_2[] = {
    { 0x07524408ULL, s_tr_12_2_0, 2U },
    { 0x07525D58ULL, s_tr_12_2_1, 1U },
};
static const uint32_t s_tr_12_3_0[] = { 0x1E201000U, 0xD65F03C0U };
static const uint32_t s_tr_12_3_1[] = { 0x1E201000U };
static const uint32_t s_tr_12_3_2[] = { 0x1E201000U };
static const PatchTarget s_tr_targets_12_3[] = {
    { 0x07524408ULL, s_tr_12_3_0, 2U },
    { 0x07525D58ULL, s_tr_12_3_1, 1U },
    { 0x0752597CULL, s_tr_12_3_2, 1U },
};
static const uint32_t s_tr_12_4_0[] = { 0x1E221000U, 0xD65F03C0U };
static const uint32_t s_tr_12_4_1[] = { 0x1E221000U };
static const uint32_t s_tr_12_4_2[] = { 0x1E221000U };
static const PatchTarget s_tr_targets_12_4[] = {
    { 0x07524408ULL, s_tr_12_4_0, 2U },
    { 0x07525D58ULL, s_tr_12_4_1, 1U },
    { 0x0752597CULL, s_tr_12_4_2, 1U },
};
static const uint32_t s_tr_13_1_0[] = { 0x1E201000U };
static const PatchTarget s_tr_targets_13_1[] = {
    { 0x07525D48ULL, s_tr_13_1_0, 1U },
};
static const uint32_t s_tr_13_2_0[] = { 0x1E221000U };
static const PatchTarget s_tr_targets_13_2[] = {
    { 0x07525D48ULL, s_tr_13_2_0, 1U },
};
static const uint32_t s_tr_14_1_0[] = { 0x1E2A1000U };
static const PatchTarget s_tr_targets_14_1[] = {
    { 0x07525E64ULL, s_tr_14_1_0, 1U },
};
static const uint32_t s_tr_14_2_0[] = { 0x1E281000U };
static const PatchTarget s_tr_targets_14_2[] = {
    { 0x07525E64ULL, s_tr_14_2_0, 1U },
};

const TierFeature g_tiers[FNP_TIER_COUNT] = {
    { "atk", "Lực đánh / Sát thương gốc (ATK)", "Lực đánh / Sát thương gốc (ATK)", 5U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "100K (An toàn)", "100K", "100k", s_tr_targets_0_1, 1U },
        { "1M (Cao)", "1M", "1m", s_tr_targets_0_2, 1U },
        { "16.7M (Tối đa)", "16.7M", "16.7m", s_tr_targets_0_3, 1U },
        { "300K (Trung bình)", "300K", "300k", s_tr_targets_0_4, 1U },
    }, { 1U, 2U, 5U, 3U, 4U } },
    { "critDmg", "Hệ số sát thương chí mạng", "Hệ số sát thương chí mạng", 4U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "4x (Vừa)", "4x", "4x", s_tr_targets_1_1, 1U },
        { "16x (Cao)", "16x", "16x", s_tr_targets_1_2, 1U },
        { "31x (Tối đa)", "31x", "31x", s_tr_targets_1_3, 1U },
    }, { 1U, 2U, 3U, 4U } },
    { "cd", "Hồi chiêu vũ khí (giảm thời gian nạp đạn)", "Hồi chiêu vũ khí (bắn liên tục)", 3U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "0.25 giây (Ổn định)", "0.25s", "0.25", s_tr_targets_2_1, 1U },
        { "0.125 giây (Tối đa)", "0.125s", "0.125", s_tr_targets_2_2, 1U },
    }, { 1U, 2U, 3U } },
    { "skillCd", "Hồi chiêu kỹ năng chủ động (Active Skill)", "Hồi chiêu kỹ năng chủ động", 4U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "1.0 giây (Nhanh)", "1.0s", "1.0", s_tr_targets_3_1, 1U },
        { "0.5 giây (Rất nhanh)", "0.5s", "0.5", s_tr_targets_3_2, 1U },
        { "0.25 giây (Tối đa)", "0.25s", "0.25", s_tr_targets_3_3, 1U },
    }, { 1U, 2U, 3U, 4U } },
    { "move", "Tốc độ di chuyển Hero & Pet", "Tốc độ chạy (Hero + Pet)", 4U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "12.0 (Vừa)", "12.0", "12", s_tr_targets_4_1, 6U },
        { "16.0 (Nhanh)", "16.0", "16", s_tr_targets_4_2, 6U },
        { "24.0 (Rất nhanh)", "24.0", "24", s_tr_targets_4_3, 6U },
    }, { 1U, 2U, 3U, 4U } },
    { "hpRegen", "Hồi máu tự động (chạy cả khi đầy HP - tránh dùng với build máu thấp)", "Hồi máu tự động nhanh", 3U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "16% HP mỗi 1 giây", "16%/1s", "16", s_tr_targets_5_1, 2U },
        { "31% HP mỗi 0.5 giây", "31%/0.5s", "31", s_tr_targets_5_2, 2U },
    }, { 1U, 2U, 3U } },
    { "bossChest", "Rương Boss luôn ra 3 hoặc 5 kỹ năng (full KN tự bù Thịt/Vàng)", "Rương Boss nhiều kỹ năng (3 hoặc 5)", 3U, {
        { "Gốc (Ngẫu nhiên 1/3/5)", "Gốc", "off", NULL, 0U },
        { "Luôn 3 kỹ năng", "3 KN", "3kn", s_tr_targets_6_1, 1U },
        { "Luôn 5 kỹ năng", "5 KN", "5kn", s_tr_targets_6_2, 1U },
    }, { 1U, 2U, 3U } },
    { "skillMultiLvl", "Số sao tăng mỗi lần chọn kỹ năng", "Tăng nhiều sao mỗi lần chọn kỹ năng", 4U, {
        { "Gốc (+1 sao / lần)", "+1s", "off", NULL, 0U },
        { "+2 sao / lần", "+2s", "+2", s_tr_targets_7_1, 1U },
        { "+3 sao / lần", "+3s", "+3", s_tr_targets_7_2, 1U },
        { "Lên thẳng Max 5 sao", "Max 5s", "max", s_tr_targets_7_3, 1U },
    }, { 1U, 2U, 3U, 4U } },
    { "expRate", "Hệ số nhân EXP (dùng riêng hoặc chung với 1 viên = 1 cấp)", "Nhân lượng EXP nhặt được (2x–16x)", 5U, {
        { "Gốc (1x)", "1x", "off", NULL, 0U },
        { "2.0x", "2x", "2x", s_tr_targets_8_1, 1U },
        { "4.0x", "4x", "4x", s_tr_targets_8_2, 1U },
        { "8.0x", "8x", "8x", s_tr_targets_8_3, 1U },
        { "16.0x", "16x", "16x", s_tr_targets_8_4, 1U },
    }, { 1U, 2U, 3U, 4U, 5U } },
    { "goldRate", "Hệ số nhân Vàng nhặt trong trận", "Nhân Vàng rơi trong trận (2x–16x)", 5U, {
        { "Gốc (1x)", "1x", "off", NULL, 0U },
        { "2.0x", "2x", "2x", s_tr_targets_9_1, 1U },
        { "4.0x", "4x", "4x", s_tr_targets_9_2, 1U },
        { "8.0x", "8x", "8x", s_tr_targets_9_3, 1U },
        { "16.0x", "16x", "16x", s_tr_targets_9_4, 1U },
    }, { 1U, 2U, 3U, 4U, 5U } },
    { "shape", "Phóng to kích thước đạn & chiêu thức", "Phóng to phạm vi chiêu thức", 4U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "2.0x (Vừa)", "2x", "2x", s_tr_targets_10_1, 1U },
        { "4.0x (Rộng - Khuyên dùng)", "4x", "4x", s_tr_targets_10_2, 1U },
        { "8.0x (Toàn màn hình)", "8x", "8x", s_tr_targets_10_3, 1U },
    }, { 1U, 2U, 3U, 4U } },
    { "life", "Thời gian tồn tại đạn & chiêu thức", "Tăng thời gian tồn tại đạn/chiêu", 4U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "2.0x (Vừa)", "2x", "2x", s_tr_targets_11_1, 1U },
        { "4.0x (Lâu - Khuyên dùng)", "4x", "4x", s_tr_targets_11_2, 1U },
        { "8.0x (Tối đa - dễ đầy đạn)", "8x", "8x", s_tr_targets_11_3, 1U },
    }, { 1U, 2U, 3U, 4U } },
    { "bspeed", "Tốc độ đạn bay (chọn phạm vi áp dụng)", "Tốc độ đạn bay", 5U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "2.0x (Vũ khí thường & AoE)", "2x Cơ bản", "2x", s_tr_targets_12_1, 2U },
        { "4.0x (Vũ khí thường & AoE)", "4x Cơ bản", "4x", s_tr_targets_12_2, 2U },
        { "2.0x (Toàn bộ vũ khí + Drone/Bom)", "2x Full", "2xfull", s_tr_targets_12_3, 3U },
        { "4.0x (Toàn bộ vũ khí + Drone/Bom)", "4x Full", "4xfull", s_tr_targets_12_4, 3U },
    }, { 1U, 2U, 3U, 4U, 5U } },
    { "aoeShape", "Phóng to vòng AoE (Tỏi, Từ trường, vùng tỏa)", "Vòng AoE to hơn (Tỏi / Từ trường)", 3U, {
        { "Gốc (Tắt)", "Gốc", "off", NULL, 0U },
        { "2.0x (Vừa)", "2x", "2x", s_tr_targets_13_1, 1U },
        { "4.0x (Rộng)", "4x", "4x", s_tr_targets_13_2, 1U },
    }, { 1U, 2U, 3U } },
    { "aoeTick", "Tốc độ nhịp sát thương vòng AoE (Tỏi / Từ trường)", "Vòng AoE gây sát thương nhanh hơn", 3U, {
        { "Gốc (1x)", "1x", "off", NULL, 0U },
        { "Nhanh 4 lần (nhịp 0.25x)", "4x nhanh", "4x", s_tr_targets_14_1, 1U },
        { "Nhanh 8 lần (nhịp 0.125x)", "8x nhanh", "8x", s_tr_targets_14_2, 1U },
    }, { 1U, 2U, 3U } },
};

const MenuGroup g_menu_groups[FNP_MENU_GROUP_COUNT] = {
    { "stealth", "Bảo vệ & Ẩn dấu vết", true, 3U, {
        { ITEM_TOGGLE, 0U },
        { ITEM_TOGGLE, 1U },
        { ITEM_TOGGLE, 2U },
    } },
    { "combat", "Sát thương & Chiến đấu", false, 7U, {
        { ITEM_TIER, 0U },
        { ITEM_TOGGLE, 5U },
        { ITEM_TIER, 1U },
        { ITEM_TOGGLE, 6U },
        { ITEM_TOGGLE, 7U },
        { ITEM_TOGGLE, 8U },
        { ITEM_TOGGLE, 9U },
    } },
    { "weapon", "Vũ khí, Chiêu & AoE", false, 9U, {
        { ITEM_TIER, 2U },
        { ITEM_TIER, 3U },
        { ITEM_TIER, 10U },
        { ITEM_TIER, 11U },
        { ITEM_TIER, 12U },
        { ITEM_TOGGLE, 17U },
        { ITEM_TIER, 13U },
        { ITEM_TIER, 14U },
        { ITEM_TOGGLE, 16U },
    } },
    { "survival", "Sinh tồn, Quái & Pet", false, 7U, {
        { ITEM_TOGGLE, 3U },
        { ITEM_TIER, 5U },
        { ITEM_TOGGLE, 4U },
        { ITEM_TOGGLE, 13U },
        { ITEM_TIER, 4U },
        { ITEM_TOGGLE, 14U },
        { ITEM_TOGGLE, 15U },
    } },
    { "farm", "Farm, Rương & Tiện ích", false, 8U, {
        { ITEM_TIER, 6U },
        { ITEM_TIER, 7U },
        { ITEM_TOGGLE, 11U },
        { ITEM_TIER, 8U },
        { ITEM_TIER, 9U },
        { ITEM_TOGGLE, 10U },
        { ITEM_TOGGLE, 12U },
        { ITEM_TOGGLE, 18U },
    } },
};

const PresetDef g_builtin_presets[FNP_BUILTIN_PRESET_CNT] = {
    { "safe", "PvE An Toàn (Ẩn 28 lõi | ATK gốc | Rương 3 KN)", "Combo PvE An Toàn ON (Ẩn 28 lõi + ATK gốc + Bất tử/Chống debuff + Crit + Hồi chiêu 0.25s + To 2x + Rương 3 KN).", { true, false, false, true, true, true, true, false, false, false, true, false, true, false, false, false, false, false, false }, { 1U, 2U, 2U, 1U, 1U, 1U, 2U, 1U, 1U, 1U, 2U, 1U, 1U, 1U, 1U } },
    { "fast", "Leo Ải Nhanh (Ẩn 28 lõi | 1M ATK | Rương 5 KN | +2s)", "Combo Leo Ải Nhanh ON (Ẩn 28 lõi + 1M ATK + Rương 5 KN + Chọn KN +2 sao + Xóa khiên quái).", { true, false, false, true, true, false, false, false, false, true, true, false, true, false, false, false, false, false, false }, { 3U, 1U, 2U, 1U, 2U, 1U, 3U, 2U, 1U, 1U, 2U, 1U, 1U, 1U, 1U } },
    { "clear", "Xả Toàn Màn (Ẩn 28+4 | 1M ATK | Rương 5 KN | Max 5s)", "Combo Xả Toàn Màn ON (Ẩn 28+4 + 1M ATK + Rương 5 KN + Max 5 sao + To/Tồn tại 4x + Hồi chiêu 0.125s).", { true, true, false, true, true, true, true, true, false, true, true, false, true, false, false, false, false, false, false }, { 3U, 1U, 3U, 3U, 3U, 1U, 3U, 4U, 1U, 1U, 3U, 3U, 1U, 1U, 1U } },
};

const OrigEntry *fnp_find_orig(uint64_t rva) {
    for (size_t i = 0; i < FNP_STATIC_ORIG_COUNT; i++) {
        if (g_static_orig[i].rva == rva) return &g_static_orig[i];
    }
    for (size_t i = 0; i < FNP_LEGACY_ORIG_COUNT; i++) {
        if (g_legacy_orig[i].rva == rva) return &g_legacy_orig[i];
    }
    return NULL;
}

int fnp_find_toggle_by_key(const char *key) {
    if (!key) return -1;
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        if (fnp_strcasecmp(g_toggles[i].key, key) == 0) return (int)i;
    }
    return -1;
}

int fnp_find_tier_by_key(const char *key) {
    if (!key) return -1;
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        if (fnp_strcasecmp(g_tiers[i].key, key) == 0) return (int)i;
    }
    return -1;
}

int fnp_find_preset_by_name(const char *name) {
    if (!name) return -1;
    for (size_t i = 0; i < FNP_BUILTIN_PRESET_CNT; i++) {
        if (fnp_strcasecmp(g_builtin_presets[i].cli_name, name) == 0) return (int)i;
    }
    return -1;
}

int fnp_parse_tier_level(const TierFeature *tf, const char *arg) {
    if (!tf || !arg || !*arg) return 0;
    // Direct aliases ("off", "goc", "0", or level cli_alias / badge)
    if (fnp_strcasecmp(arg, "off") == 0 || fnp_strcasecmp(arg, "goc") == 0 ||
        fnp_strcasecmp(arg, "0") == 0) {
        return 1;
    }
    for (uint8_t i = 0; i < tf->level_count; i++) {
        if (tf->levels[i].cli_alias && fnp_strcasecmp(arg, tf->levels[i].cli_alias) == 0) {
            return (int)(i + 1);
        }
        if (tf->levels[i].badge && fnp_strcasecmp(arg, tf->levels[i].badge) == 0) {
            return (int)(i + 1);
        }
    }
    // 1-based numeric index matching Lua TIERED level index
    uint64_t idx = 0;
    if (fnp_parse_u64_dec(arg, &idx) && idx >= 1 && idx <= tf->level_count) {
        return (int)idx;
    }
    return 0;
}

static bool words_equal(const uint32_t *a, const uint32_t *b, uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        if (a[i] != b[i]) return false;
    }
    return true;
}

bool fnp_is_known_words_for_rva(uint64_t rva, const uint32_t *words, uint8_t count) {
    const OrigEntry *orig = fnp_find_orig(rva);
    if (orig && orig->count == count && words_equal(orig->words, words, count)) {
        return true;
    }
    for (size_t i = 0; i < FNP_TOGGLE_COUNT; i++) {
        const ToggleFeature *t = &g_toggles[i];
        for (uint8_t j = 0; j < t->target_count; j++) {
            if (t->targets[j].rva == rva && t->targets[j].count == count &&
                words_equal(t->targets[j].words, words, count)) {
                return true;
            }
        }
    }
    for (size_t i = 0; i < FNP_TIER_COUNT; i++) {
        const TierFeature *tf = &g_tiers[i];
        for (uint8_t l = 1; l < tf->level_count; l++) {
            const TierLevel *lv = &tf->levels[l];
            for (uint8_t j = 0; j < lv->target_count; j++) {
                if (lv->targets[j].rva == rva && lv->targets[j].count == count &&
                    words_equal(lv->targets[j].words, words, count)) {
                    return true;
                }
            }
        }
    }
    return false;
}
