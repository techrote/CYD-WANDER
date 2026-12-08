#!/usr/bin/env python3
"""Report classic ESP32 ABI layouts and, when present, linked ELF/image sizes.

The target compiler emits a data-only layout probe; it is never flashed or run.
This separates compiler-proven object sizes from unmeasured physical heap use.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess

ROOT=Path(__file__).resolve().parents[1]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',type=Path,default=ROOT)
    parser.add_argument('--output',type=Path,default=ROOT/'build/qualification/firmware-resources.json')
    parser.add_argument('--pio-home',type=Path,default=Path(os.environ.get('PLATFORMIO_CORE_DIR',Path.home()/'.platformio')))
    parser.add_argument('--elf',type=Path)
    args=parser.parse_args();source=args.source_root.resolve();output=args.output.resolve()
    output.parent.mkdir(parents=True,exist_ok=True)
    build=output.parent/'target-layout';build.mkdir(exist_ok=True)
    prefix=args.pio_home/'packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-'
    compiler=Path(str(prefix)+'g++');objcopy=Path(str(prefix)+'objcopy');size=Path(str(prefix)+'size')
    names=['game_including_world_arena','world_including_arena','campaign','progress','ui_model','terrain_scene_object','terrain_arena','dma_strip_pair','worker_stack_requested','save_payload','journal_record','save_adapter_local_arrays','load_adapter_local_arrays','serial_parser','serial_receive_buffer_requested']
    has_transfer='wander/journal_transfer.h' in (source/'src/platform/esp32/main.cpp').read_text()
    transfer_header='#include \"wander/journal_transfer.h\"\n' if has_transfer else ''
    transfer_sizes=',sizeof(wander::journal_transfer::Parser),512' if has_transfer else ',0,256'
    probe=build/'layout.cpp'
    probe.write_text(transfer_header+'#include "wander/game.h"\n#include "wander/storage.h"\n#include "src/render/world.cpp"\nextern "C" __attribute__((used)) const uint32_t wander_resource_layout[]={sizeof(wander::Game),sizeof(wander::World),sizeof(wander::Campaign),sizeof(wander::Progress),sizeof(wander::UiModel),sizeof(visions::population::Worlds),wander::kWorldBytes,2*320*8*2,4096,wander::kSaveSize,wander::storage::kRecordSize,wander::kSaveSize+2*wander::storage::kRecordSize,wander::kSaveSize+2*wander::storage::kRecordSize'+transfer_sizes+'};\n')
    obj=build/'layout.o';binary=build/'layout.bin'
    command=[str(compiler),'-std=gnu++17','-O2','-DARDUINO=10819','-DARDUINO_ARCH_ESP32','-DWANDER_ESP32=1','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections','-I'+str(source/'include'),'-I'+str(source),'-c',str(probe),'-o',str(obj)]
    subprocess.run(command,check=True)
    subprocess.run([str(objcopy),'-O','binary','--only-section=.rodata.wander_resource_layout',str(obj),str(binary)],check=True)
    data=binary.read_bytes()
    if len(data)!=len(names)*4:raise RuntimeError('Target ABI probe layout missing or wrong size')
    layout=dict(zip(names,struct.unpack('<'+'I'*len(names),data)))
    if layout['terrain_arena']!=101376 or layout['dma_strip_pair']!=10240:raise RuntimeError('Classic CYD arena/strip contract changed')
    if layout['game_including_world_arena']>106496:raise RuntimeError('Game owner exceeds explicit 104 KiB budget')
    for key,limit in {'terrain_scene_object':128,'ui_model':192,'serial_parser':320}.items():
        if layout[key]>limit:raise RuntimeError(key+' exceeds explicit embedded budget')
    def git(*arguments):return subprocess.check_output(['git',*arguments],cwd=source,text=True).strip()
    result={'schema':1,'source_commit':git('rev-parse','HEAD'),'source_tree':git('rev-parse','HEAD^{tree}'),'source_dirty':bool(git('status','--porcelain','--untracked-files=all')),'target':'classic ESP32 Xtensa LX6, 32-bit, no PSRAM','compiler':subprocess.check_output([str(compiler),'--version'],text=True).splitlines()[0],'layout_method':'data-only target-compiled object with firmware Arduino/ESP32 defines; no target execution','layout_compile_command':command,'layout_bytes':layout,'serial_rx_extra_request_vs_baseline':layout['serial_receive_buffer_requested']-256,'layout_probe_sha256':hashlib.sha256(data).hexdigest(),'known_persistent_heap_requests':layout['game_including_world_arena']+layout['terrain_scene_object']+layout['dma_strip_pair']+layout['worker_stack_requested']+layout['serial_receive_buffer_requested'],'region_change_additional_scene_peak':layout['terrain_scene_object'],'largest_explicit_heap_request':layout['game_including_world_arena'],'physical_device_tested':False,'budget_bytes':{'static_dram':32768,'image':573440,'partition':1310720,'game':106496,'terrain_scene':128,'ui_model':192,'serial_parser':320},'notes':['World arena is embedded in Game; do not add it a second time.','Two DMA strips are individually allocated 5120-byte internal DMA blocks.','A region transition allocates the new bounded scene object before deleting the previous one; arena is reused.','Worker stack request excludes task-control blocks and scheduler overhead.','Serial parser is static storage, already included in linked DRAM; UART receive buffer is a separate framework runtime request (256 baseline, 512 with import).','Framework, display-driver, NVS, scheduler, loop/other task stacks and allocator overhead are not inferred from this layout table.','Save/load array figures exclude nested codec frames and compiler stack spills; board stack high-water telemetry is required.','Runtime free/minimum/largest-block internal and DMA heap, fragmentation, DMA timing and physical FPS remain unmeasured without a board.']}
    elf=(args.elf or source/'.pio/build/cyd/firmware.elf').resolve()
    if elf.is_file():
        sections={}
        for line in subprocess.check_output([str(size),'-A','--radix=10',str(elf)],text=True).splitlines():
            fields=line.split()
            if len(fields)>=3 and fields[0].startswith('.'):
                sections[fields[0]]=int(fields[1])
        image=elf.with_name('firmware.bin')
        result['linked_elf']={'sha256':hashlib.sha256(elf.read_bytes()).hexdigest(),'section_bytes':sections,'static_dram_bytes':sum(sections.get(key,0) for key in ('.dram0.data','.dram0.bss','.noinit')),'image_bytes':image.stat().st_size if image.is_file() else None,'app_partition_bytes':1310720}
        if result['linked_elf']['static_dram_bytes']>32768:raise RuntimeError('Static DRAM exceeds explicit 32 KiB budget')
        if image.is_file() and image.stat().st_size>573440:raise RuntimeError('Firmware image exceeds explicit 560 KiB budget')
        if image.is_file() and image.stat().st_size>1310720:raise RuntimeError('Firmware image exceeds pinned app partition')
    output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({'report':str(output),'layout_bytes':layout,'serial_rx_extra_request_vs_baseline':layout['serial_receive_buffer_requested']-256,'linked_elf_present':'linked_elf' in result,'physical_device_tested':False}))

if __name__=='__main__':main()
