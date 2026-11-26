#include "cli.h"
#include "strutil.h"
#include "sys.h"

int app_main(int argc, char **argv) {
    CliOptions opts;
    fnp_memset(&opts, 0, sizeof(opts));
    fnp_strlcpy(opts.data_dir, FNP_DEFAULT_DATA_DIR, sizeof(opts.data_dir));

    char *pos_args[64];
    int pos_cnt = 0;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (fnp_strcmp(a, "--pid") == 0) {
            if (i + 1 >= argc) {
                fnp_eprintf("Thiếu giá trị cho --pid.\n");
                return 2;
            }
            int32_t pid = 0;
            if (!fnp_parse_i32_dec(argv[++i], &pid) || pid <= 0) {
                fnp_eprintf("PID không hợp lệ: %s\n", argv[i]);
                return 2;
            }
            opts.explicit_pid = (int)pid;
        } else if (fnp_strcmp(a, "--data-dir") == 0) {
            if (i + 1 >= argc) {
                fnp_eprintf("Thiếu giá trị cho --data-dir.\n");
                return 2;
            }
            fnp_strlcpy(opts.data_dir, argv[++i], sizeof(opts.data_dir));
        } else if (fnp_strcmp(a, "--no-stealth") == 0) {
            opts.no_stealth = true;
        } else if (fnp_strcmp(a, "--force") == 0) {
            opts.force = true;
        } else if (fnp_strcmp(a, "--kv") == 0) {
            opts.emit_kv = true;
        } else if (fnp_strcmp(a, "-h") == 0 || fnp_strcmp(a, "--help") == 0) {
            fnp_print_usage(argc > 0 ? argv[0] : "fnp");
            return 0;
        } else if (pos_cnt < 64) {
            pos_args[pos_cnt++] = argv[i];
        }
    }

    fnp_snprintf(opts.combo_path, sizeof(opts.combo_path), "%s/%s",
                 opts.data_dir, FNP_COMBO_FILENAME);

    if (pos_cnt == 0) {
        return fnp_run_interactive(&opts);
    }
    return fnp_run_command(&opts, pos_cnt, pos_args);
}
