import pefile
pe = pefile.PE(r"C:\Windows\SysWOW64\winmm.dll")
with open("winmm_exports.h", "w") as out:
    for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        if sym.name:
            fn = sym.name.decode()
            out.write(f'#pragma comment(linker, "/export:{fn}=C:\\\\Windows\\\\SysWOW64\\\\winmm.{fn},@{sym.ordinal}")\n')
