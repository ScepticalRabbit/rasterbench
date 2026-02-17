I want you to write a highly performant software rasteriser in C.

Place all code you write in the X directory.

Use the mesh data in the input-data directory to test the rasteriser. The data is a finite element simulation with linear elements the fields are the nodal displacement fields. The mesh file has the following format: The coords csv file has 24 nodes and X,Y,Z,W coords - you can ignore the W coord as it is always 1 - the csv file for the coords is therefore 24x4. The connectivity file has 44 elements with each element having 3 nodes. Each row of the connectivity file is an element where the value at a column tells you which node (i.e. row in the coords file) to use. For the field data assume disp_x is index 0 disp_y is index 1 and disp_z is index 2. Each field file has 24 rows (one for each node and the same as the number of coords). The number of columns in the field files are the 9 time steps. You only need to render the last time step to compare to the gold output (index 8).
 
Use the following camera parameters to render the image:

pixels num = [250,400]
pixel size = [5.3e-6,5.3e-6]
focal length = 50.0e-3

Cam to world mat:
[8.660e-1,8.682e-2,-4.924e-1,]
[0.000e0,9.848e-1,1.736e-1,]
[5.000e-1,-1.504e-1,8.529e-1,]

World to cam mat:
[8.660e-1,-0.000e0,5.000e-1,]
[8.682e-2,9.848e-1,-1.504e-1,]
[-4.924e-1,1.736e-1,8.529e-1,]

fov_leng=[0.012276279441628828,0.01803150343436195]
image_dist=0.4632558279859935

Camera position:
[-2.231e-1,8.794e-2,3.976e-1,]

ROI center position:
[5.000e-3,7.500e-3,2.500e-3,]

Here is a breakdown of the steps you will need to complete for this task:
- Load the mesh and fields from the CSV files.
- Implement a camera model that matches the camera parameters
- Implement a maths library to perform the required vector and matrix operations
- Implement a rasterisation algorithm
- Render the displacement fields to a set of images where the rendered value is the displacement field.
- Save the images in .ppm and in .csv format to the raster-output directory.
- Compare the images to the images in gold-output directory.
- If the images are different locate and fix the issue in the rasteriser. Repeat updating the code until, rendering the images and comparing to the gold images until there is no difference between your output and the gold output.

Make sure you implement subsample anti-aliasing with 2x2 pixel subsampling.

Set the output double image buffer to zero. Then render the displacement field values as doubles into the buffer. When saving the rendered ppm images of the displacement field scale the images such that 0 is the minimum displacement value in the image and 255 is the max displacement in the image.   

Do not stop finding and fixing bugs until your output images exactly match the gold output .ppm and .csv files.



ADDITIONAL:
In the future the rasterer will need to handle elements with more nodes (quads and higher order quads) which will only be runtime known. The rasterer also needs to be able to handle a run time known number of fields. Hence you will need to allocate some buffers on the heap to deal with this rather than explicitly coding an implementation that assumes 3 nodes per element or 3 fields.
