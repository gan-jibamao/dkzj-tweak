import struct
class MD:
    def __init__(s, path='global-metadata.dat'):
        s.d=open(path,'rb').read()
        H=struct.unpack_from('<64i',s.d,0)
        s.H=H
        s.STR=H[6]; s.STRSZ=H[7]
        s.IM=H[42]; s.IMSZ=H[43]
        s.TD=H[40]; s.TDSZ=H[41]
        s.FD=H[24]; s.FDSZ=H[25]
        s.MD=H[12]; s.MDSZ=H[13]
        s.PD=H[10]; s.PSZ=H[11]
        s.ntypes=s.TDSZ//88
        s.types=[]
        for i in range(s.ntypes):
            w=struct.unpack_from('<16I',s.d,s.TD+i*88)
            cnt=struct.unpack_from('<8H',s.d,s.TD+i*88+64)
            bf,tok=struct.unpack_from('<2I',s.d,s.TD+i*88+80)
            s.types.append(dict(i=i,name=s.s(w[0]),ns=s.s(w[1]),byval=w[2],decl=w[3],parent=w[4],elem=w[5],gc=w[6],
                flags=w[7],fieldStart=w[8],methodStart=w[9],eventStart=w[10],propertyStart=w[11],
                nestedStart=w[12],ifaceStart=w[13],vtableStart=w[14],ifaceOffStart=w[15],
                mcount=cnt[0],pcount=cnt[1],fcount=cnt[2],ecount=cnt[3],ncount=cnt[4],vcount=cnt[5],icount=cnt[6],iocount=cnt[7],
                bitfield=bf,token=tok))
        # images
        s.images=[]
        n=s.IMSZ//40
        for i in range(n):
            w=struct.unpack_from('<10I',s.d,s.IM+i*40)
            s.images.append(dict(name=s.s(w[0]),astart=w[1],tstart=w[2],tcount=w[3]))
        # map type index -> image
        s.timg=[None]*s.ntypes
        for im in s.images:
            for t in range(im['tstart'],im['tstart']+im['tcount']):
                if t<s.ntypes: s.timg[t]=im['name']
        s.bykey={}
        for t in s.types:
            s.bykey.setdefault((t['ns'],t['name']),t['i'])
    def s(s,off):
        if off<0 or off>=s.STRSZ: return '?'
        e=s.d.find(b'\0',s.STR+off); return s.d[s.STR+off:e].decode('utf-8','replace')
    def fields(s,ti):
        t=s.types[ti]; out=[]
        for k in range(t['fcount']):
            off=s.FD+(t['fieldStart']+k)*12
            ni,ty,tok=struct.unpack_from('<3I',s.d,off)
            out.append((s.s(ni),ty,tok))
        return out
    def methods(s,ti):
        t=s.types[ti]; out=[]
        for k in range(t['mcount']):
            off=s.MD+(t['methodStart']+k)*36
            ni,decl,ret,retTok,pstart,gc,tok=struct.unpack_from('<7I',s.d,off)
            fl,ifl,slot,pc=struct.unpack_from('<4H',s.d,off+28)
            out.append(dict(name=s.s(ni),decl=decl,ret=ret,pstart=pstart,gc=gc,token=tok,flags=fl,iflags=ifl,slot=slot,pc=pc))
        return out
    def props(s,ti):
        t=s.types[ti]; out=[]
        for k in range(t['pcount']):
            off=s.PD+(t['propertyStart']+k)*20
            w=struct.unpack_from('<5I',s.d,off)
            out.append((s.s(w[0]),w[1],w[2],w[3],w[4]))
        return out
    def parents(s,ti):
        r=[]; t=s.types[ti]
        seen=0
        while t['i']>=0 and t['i']<s.ntypes and seen<20:
            # parent is a type index (byval?) -> resolve through byval list? try match byval index
            break
        return r
if __name__=='__main__':
    m=MD()
    print('types',m.ntypes,'images',len(m.images))
    for im in m.images[:200]:
        print(im['tcount'], im['name'])
