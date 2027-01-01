import onnx, sys, collections, numpy as np
from onnx import numpy_helper as nh
for f in sys.argv[1:]:
    m=onnx.load(f,load_external_data=False); g=m.graph
    print('#### ',f,'ir',m.ir_version,'opset',[(o.domain,o.version) for o in m.opset_import])
    print('IN',[(i.name,[d.dim_value or d.dim_param for d in i.type.tensor_type.shape.dim],i.type.tensor_type.elem_type) for i in g.input][:12],len(g.input))
    print('OUT',[(i.name,[d.dim_value or d.dim_param for d in i.type.tensor_type.shape.dim],i.type.tensor_type.elem_type) for i in g.output][:12],len(g.output))
    print('OPS',collections.Counter(n.op_type for n in g.node).most_common())
    I={i.name:i for i in g.initializer}
    T=collections.Counter(); 
    for i in g.initializer: T[(i.data_type,tuple(i.dims))]+=1
    for k,v in sorted(T.items(),key=lambda x:-np.prod(x[0][1] or [1])*x[1])[:60]: print('INIT',k,v)
    def at(n): return {a.name:(a.i if a.type==2 else a.f if a.type==1 else list(a.ints) if a.type==7 else '?') for a in n.attribute}
    for k,n in enumerate(g.node[:int(1e9)]):
        if k<260: print('N',k,n.op_type,[(x if x not in I else x+str(tuple(I[x].dims))) for x in n.input],'->',list(n.output),at(n))
