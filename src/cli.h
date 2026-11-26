#ifndef FNP_CLI_H
#define FNP_CLI_H

#include "build_config.h"
#include "proc_mem.h"
#include "patch_engine.h"
#include "combos.h"

typedef struct {
    int  explicit_pid;
    bool no_stealth;
    bool force;
    bool emit_kv;
    char data_dir[256];
    char combo_path[300];
} CliOptions;

void fnp_print_usage(const char *prog);
int  fnp_run_interactive(const CliOptions *opts);
int  fnp_run_command(const CliOptions *opts, int argc, char **argv);

#endif // FNP_CLI_H
