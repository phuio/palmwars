import sys, struct
b = open(sys.argv[1], 'rb').read()
n = struct.unpack('>H', b[76:78])[0]
ents = [struct.unpack('>4sHI', b[78+i*10:88+i*10]) for i in range(n)]
for i, (t, rid, off) in enumerate(ents):
    end = ents[i+1][2] if i+1 < n else len(b)
    print(t.decode('latin1'), rid, end-off)
