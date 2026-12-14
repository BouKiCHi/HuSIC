"""Add measurement hooks to the *temporary copy* of GME 0.6.4."""
from pathlib import Path
import sys

path = Path(sys.argv[1])
src = path.read_text()

def replace(before, after):
    global src
    if src.count(before) != 1:
        raise SystemExit(f"Unexpected libgme source near {before!r}")
    src = src.replace(before, after)

replace('#include "Hes_Cpu.h"', '''#include "Hes_Cpu.h"
extern void husic_profile_add(long);
extern void husic_profile_enter(unsigned);
extern void husic_profile_exit();''')
replace("blargg_long s_time = s.time;", """blargg_long s_time = s.time;
	blargg_long profile_prev = TIME;
	auto profile_account = [&]() {
		husic_profile_add(TIME - profile_prev);
		profile_prev = TIME;
	};""")
replace("case 0x40:{// RTI", """case 0x40:{// RTI
		profile_account();
		husic_profile_exit();""")
replace("interrupt:\n\t{\n\t\ts_time += 7;", """interrupt:
	{
		profile_account();
		husic_profile_enter(result_);
		s_time += 7;""")
replace("idle_done:\n\ts_time = 0;\nout_of_time:", """idle_done:
	profile_account();
	s_time = 0;
	profile_prev = TIME;
out_of_time:
	profile_account();""")
replace("CPU_DONE( this, TIME, result_ );\n\tCACHE_TIME();", """CPU_DONE( this, TIME, result_ );
	CACHE_TIME();
	profile_prev = TIME;""")
if "--pc" in sys.argv[2:]:
    replace("husic_profile_add(long);", "husic_profile_add(long, unsigned);")
    replace("blargg_long profile_prev = TIME;",
            "blargg_long profile_prev = TIME;\n\tunsigned profile_pc = ~0u;")
    replace("husic_profile_add(TIME - profile_prev);",
            "husic_profile_add(TIME - profile_prev, profile_pc);\n\t\tprofile_pc = ~0u;")
    replace("\nloop:\n", """
loop:
	profile_account();
	profile_pc = (unsigned(this->mmr[pc >> page_shift]) << 16) | pc;
""")
path.write_text(src)

path = path.with_name("Hes_Emu.cpp")
src = path.read_text()
replace('#include "Hes_Emu.h"', '''#include "Hes_Emu.h"
extern void husic_profile_psg(unsigned, unsigned);''')
replace("apu.write_data( t, addr, data );", """husic_profile_psg(addr, data);
		apu.write_data( t, addr, data );""")
path.write_text(src)
