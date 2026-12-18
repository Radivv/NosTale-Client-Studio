# Unpacks a NosTale .NOS archive (e.g. NSgtdData.NOS, NSlangData_UK.NOS) into a folder.
# .dat files are decoded with the nibble table + XOR 0x33, .lst files with XOR 1.
# Usage: python nosx.py <archive.NOS> <out_dir>
import struct,sys,os
CR=[0x00,0x20,0x2D,0x2E,0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x0A,0x00]
def dec_dat(b):
    out=bytearray();i=0;n=len(b)
    while i<n:
        c=b[i];i+=1
        if c==0xFF: out.append(0x0D);continue
        v=c&0x7F
        if c&0x80:
            while v>0:
                if i>=n:break
                c=b[i];i+=1
                out.append(CR[(c&0xF0)>>4])
                if v<=1:break
                s=CR[c&0xF]
                if not s:break
                out.append(s);v-=2
        else:
            while v>0:
                if i>=n:break
                out.append(b[i]^0x33);i+=1;v-=1
    return bytes(out)
def dec_lst(b):
    cnt=struct.unpack_from('<i',b,0)[0];p=4;lines=[]
    for _ in range(cnt):
        l=struct.unpack_from('<i',b,p)[0];p+=4
        lines.append(bytes(x^1 for x in b[p:p+l]));p+=l
    return b'\n'.join(lines)
src,dst=sys.argv[1],sys.argv[2]
d=open(src,'rb').read();cnt=struct.unpack_from('<i',d,0)[0];p=4
os.makedirs(dst,exist_ok=True)
for _ in range(cnt):
    num,nl=struct.unpack_from('<ii',d,p);p+=8
    name=d[p:p+nl].decode('latin1');p+=nl
    isdat,size=struct.unpack_from('<ii',d,p);p+=8
    raw=d[p:p+size];p+=size
    try: data=dec_dat(raw) if isdat else (dec_lst(raw) if size else b'')
    except Exception as e: data=b'';print('error',name,e)
    open(os.path.join(dst,name),'wb').write(data)
print(cnt,'files')
