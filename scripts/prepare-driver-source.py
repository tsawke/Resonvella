from pathlib import Path
import hashlib,json,uuid
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'references/sources/micdeck/drivers/micdeck-vad'
DEST=ROOT/'drivers/windows/resonvella-vad'
def main():
    records=[]
    for directory in ['driver/src','driver/include','shared','package','tests']:
        for source in (SOURCE/directory).rglob('*'):
            if not source.is_file() or (source.suffix not in ['.cpp','.h','.inf'] and source.name!='CMakeLists.txt'):continue
            relative=source.relative_to(SOURCE)
            name=str(relative).replace('MicDeck','Resonvella').replace('micdeck','resonvella')
            output=DEST/name;output.parent.mkdir(parents=True,exist_ok=True)
            original=source.read_bytes();text=original.decode('utf-8-sig')
            for old,new in [('MicDeck','Resonvella'),('MICDECK','RESONVELLA'),('micdeck','resonvella')]:text=text.replace(old,new)
            text=text.replace('ROOT\\RESONVELLAVAD','ROOT\\RESONVELLAVAD').replace('07/26/2026,0.3.0.0','11/15/2026,0.3.0.0')
            if source.name=='micdeck_vad_public.h':text=text.replace('0xaa275e70,0x911f,0x45ab,0x89,0xce,0xe5,0xa7,0xf3,0x71,0x18,0xa4','0x2d23d583,0x12ea,0x53b1,0xab,0x1a,0xbe,0x91,0x9a,0xcf,0xd7,0x48')
            text=text.replace('Resonvella Driver Input','Resonvella Input').replace('Resonvella Virtual Microphone','Resonvella Microphone')
            if source.name=='CMakeLists.txt':text=text.replace('enable_testing()', 'enable_testing()\nif(MSVC)\n    add_compile_options(/utf-8)\nendif()')
            output.write_text(text,encoding='utf-8')
            records.append({'source':str(relative),'target':name,'source_sha256':hashlib.sha256(original).hexdigest()})
    license_file=ROOT/'references/sources/micdeck/LICENSE'
    (DEST/'LICENSE.upstream').write_bytes(license_file.read_bytes())
    (DEST/'provenance.json').write_text(json.dumps({'upstream':'https://github.com/3godzinyL/Virtual-Soundboard-Audio-Windows-Mixer','commit':'4ec7e53c0ac37291187d92f3d75bf88af469895c','license':'MIT','scope':'PortCls virtual render/capture cable fork; not installed, loaded or qualified','changes':['Product identity, endpoint names, device ID, private property GUID, INF version/date','Portable tests use UTF-8 compilation','Original kernel-only stdint.h compatibility header supplied separately'],'files':records},indent=2),encoding='utf-8')
    print(len(records))
if __name__=='__main__':main()
