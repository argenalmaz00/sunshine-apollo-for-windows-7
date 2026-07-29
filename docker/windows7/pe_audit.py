#!/usr/bin/env python3
import pathlib, sys
import pefile

root = pathlib.Path(sys.argv[1]).resolve()
pe_files = sorted(p for p in root.rglob('*') if p.suffix.lower() in {'.exe','.dll','.sys'})
forbidden_dll_prefixes = ('api-ms-win-', 'ext-ms-win-')
forbidden_dlls = {'ucrtbase.dll','vcruntime140.dll','vcruntime140_1.dll','msvcp140.dll','windowsapp.dll'}
forbidden_imports = {
 'kernel32.dll': {'GetSystemTimePreciseAsFileTime','QueryUnbiasedInterruptTimePrecise','SetThreadDescription','GetThreadDescription','WaitOnAddress','WakeByAddressSingle','WakeByAddressAll','CreateFile2','VirtualAlloc2','GetSystemCpuSetInformation','SetThreadSelectedCpuSets','SetDefaultDllDirectories'},
 'ws2_32.dll': {'GetHostNameW','GetAddrInfoExA','GetAddrInfoExW','GetAddrInfoExCancel','GetAddrInfoExOverlappedResult'},
 'user32.dll': {'SetProcessDpiAwarenessContext','GetDpiForSystem','GetDpiForWindow','GetSystemMetricsForDpi','AdjustWindowRectExForDpi','CreateSyntheticPointerDevice','InjectSyntheticPointerInput','DestroySyntheticPointerDevice','InitializeTouchInjection','InjectTouchInput'},
 'shcore.dll': {'SetProcessDpiAwareness','GetDpiForMonitor'},
 'kernelbase.dll': {'GetSystemTimePreciseAsFileTime','SetThreadDescription','WaitOnAddress','WakeByAddressSingle','WakeByAddressAll'},
}
# System DLLs present in a normal Win7 SP1 x64 installation. Runtime libraries
# intentionally must be shipped beside Apollo and are therefore not listed.
system = {x.lower() for x in '''kernel32 user32 gdi32 advapi32 shell32 shlwapi ole32 oleaut32 uuid ws2_32 wsock32 iphlpapi crypt32 bcrypt ncrypt secur32 winhttp setupapi cfgmgr32 powrprof dwmapi dxgi d3d11 d3dcompiler_47 avrt ksuser userenv wtsapi32 winmm version comdlg32 comctl32 imm32 rpcrt4 psapi dbghelp hid wintrust normaliz dnsapi wlanapi ntdll ntoskrnl portcls newdev mf mfplat mfreadwrite mfuuid strmiids propsys mmdevapi oleacc msvcrt wldap32'''.split()}
system = {x + '.dll' for x in system}
system.update({'ntoskrnl.exe', 'portcls.sys'})
imports_lines=[]; dep_lines=[]; problems=[]
local_names={p.name.lower() for p in pe_files}
for path in pe_files:
    rel=path.relative_to(root)
    try: pe=pefile.PE(str(path), fast_load=True); pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT'], pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT']])
    except pefile.PEFormatError as e:
        problems.append(f'{rel}: invalid PE: {e}'); continue
    entries=[]
    entries.extend(getattr(pe,'DIRECTORY_ENTRY_IMPORT',[])); entries.extend(getattr(pe,'DIRECTORY_ENTRY_DELAY_IMPORT',[]))
    imports_lines.append(f'[{rel}]')
    for entry in entries:
        dll=entry.dll.decode('ascii','replace').lower()
        funcs=[]
        for item in entry.imports:
            name=item.name.decode('ascii','replace') if item.name else f'ordinal:{item.ordinal}'
            funcs.append(name)
            if name in forbidden_imports.get(dll,set()): problems.append(f'{rel}: {dll}!{name} requires Windows 8+')
        imports_lines.append(f'  {dll}: {", ".join(funcs)}')
        dep_lines.append(f'{rel} -> {dll}')
        if dll.startswith(forbidden_dll_prefixes): problems.append(f'{rel}: forbidden API-set dependency {dll}')
        if dll in forbidden_dlls: problems.append(f'{rel}: forbidden runtime dependency {dll}')
        if dll.endswith('d.dll') and dll not in system: problems.append(f'{rel}: possible debug runtime {dll}')
        if dll not in system and dll not in local_names: problems.append(f'{rel}: missing packaged dependency {dll}')
(root/'reports'/'pe-imports.txt').write_text('\n'.join(imports_lines)+'\n',encoding='utf-8')
(root/'reports'/'dependencies.txt').write_text('\n'.join(sorted(set(dep_lines)))+'\n',encoding='utf-8')
(root/'reports'/'unsupported-imports.txt').write_text('\n'.join(sorted(set(problems)))+ ('\n' if problems else ''),encoding='utf-8')
print(f'Audited {len(pe_files)} PE files; unsupported findings: {len(set(problems))}')
if problems: sys.exit(1)
