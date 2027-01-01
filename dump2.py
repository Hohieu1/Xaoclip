import onnx, sys, numpy as np
from onnx import numpy_helper as nh
f=sys.argv[1]; a,b=int(sys.argv[2]),int(sys.argv[3])
m=onnx.load(f,load_external_data=False); g=m.graph; I={i.name:i for i in g.initializer}; C={}
for n in g.node:
    if n.op_type=='Constant':
        for t in n.attribute:
            if t.name=='value': C[n.output[0]]=nh.to_array(t.t)
def s(x):
    if x in I: return x+str(tuple(I[x].dims))
    if x in C: v=C[x]; return 'K'+(repr(v.tolist()) if v.size<9 else str(v.shape)+str(v.dtype)+repr(v.reshape(-1)[:4].tolist()))
    return x
print('####',f,len(g.node))
if a==0:
    for i in g.initializer: print('I',i.name,i.data_type,tuple(i.dims),{e.key:e.value for e in i.external_data},len(i.raw_data))
    for n in g.node:
        if n.op_type in('MatMulInteger','LayerNormalization','MatMul','Conv'): print('M',n.op_type,[s(x) for x in n.input],'->',list(n.output))
k=0
for n in g.node:
    if n.op_type=='Constant': continue
    if a<=k<b: print('N',k,n.op_type,[s(x) for x in n.input],'->',list(n.output),{t.name:(t.i if t.type==2 else t.f if t.type==1 else list(t.ints) if t.type==7 else '?') for t in n.attribute})
    k+=1
