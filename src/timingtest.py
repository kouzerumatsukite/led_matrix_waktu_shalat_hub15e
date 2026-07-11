r_displayRow = 0
r_displayPlane = 0
r_displayFrame = 0
r_displayFrames = 1
r_frames = 0
z = open("test.txt",'w')


for k in range(16*8*4*2):
 if(r_displayRow>=16):
  if(r_displayFrame<r_displayFrames):
   r_displayFrame+=1
  else:
   r_displayFrame =0
   r_displayPlane+=1
  if(r_displayPlane>7):
   r_displayPlane=0
   r_frames+=1
  r_displayRow =0
 f = r_displayRow
 r_displayRow += 1
 z.write(str(f).zfill(2)+" "+str(r_displayPlane).zfill(1)+" "+str(r_displayFrame).zfill(1)+" "+str(r_frames).zfill(2)+"\n")