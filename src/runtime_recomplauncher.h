// SPDX-License-Identifier: GPL-2.0-or-later
/* RecompLauncher's achievements (runtime_recomplauncher.c). Without RecompLauncher every call does nothing. */
#pragma once
int runtime_recomplauncher_start(void);  /* 1: just connected for the first time, tell it what the player already has */
int runtime_recomplauncher_quiet(void);  /* 1: it shows the notice, ours stays hidden */
void runtime_recomplauncher_trophy(int id,int earlier);
void runtime_recomplauncher_save_loaded(void);
void runtime_recomplauncher_casual(const char *reason);
