"""Limit UE's per-file compression scratch space. Offsets in the index stay global."""
from pathlib import Path
CHUNK = 1 << 26
def split():
    with Path('QA/Land45/Relief45.bin').open('rb') as source:
        i=0
        while buf:=source.read(CHUNK):
            Path(f'Content/Drive/Detail45_{i:02}.bin').write_bytes(buf)
            i+=1
        print('Split',source.tell(),'bytes into',i,'parts')
if __name__=='__main__':split()
