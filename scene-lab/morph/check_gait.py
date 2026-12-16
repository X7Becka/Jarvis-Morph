from ink import paw,scene
for i in (6,7,8,9,10,11,20,24,25,26,27,32,87):
    for rear in (False,True):
        for offset in (0,.15):
            points=[paw(k/20,rear,offset,i==9) for k in range(21)]
            contact=[b[0]-a[0] for a,b in zip(points,points[1:]) if a[1]==b[1]==133]
            assert len(contact)>=7 and all(abs(v+5)<1e-6 for v in contact),(i,contact)
            assert any(a[0]<b[0] and b[1]<120 for a,b in zip(points,points[1:]))
    # Verify the rasterized front paw retreats at the same rate as the road.
    for k in range(8):
        pic,_,_=scene(i,None,k/20)
        assert pic.getpixel((138-5*k,133))
print('13 runners, 52 legs: -5 px/frame during stance')
