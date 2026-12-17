MVS-Texturing
--------------------------------------------------------------------------------

Welcome to our project that textures 3D reconstructions from images.
This project focuses on 3D reconstructions generated using structure from
motion and multi-view stereo techniques, however, it is not limited to this
setting.

The algorithm was published in Sept. 2014 on the
*European Conference on Computer Vision* in 
[Let There Be Color! Large-Scale Texturing of 3D Reconstructions](https://download.mmag.hrz.tu-darmstadt.de/media/FB20/GCC/paper/Waechter-2014-LTB.pdf)
see publication details below.

Dependencies
--------------------------------------------------------------------------------

The code and the build system have the following prerequisites:

- cmake (>= 3.1)
- git
- make
- gcc (>= 5.0.0) or a compatible compiler
- libpng, libjpg, libtiff, libtbb


Furthermore the build system automatically downloads and compiles the following
dependencies (so there is nothing you need to do here):

- rayint
    https://github.com/nmoehrle/rayint
- Eigen
    https://libeigen.gitlab.io
- Multi-View Environment
    https://github.com/simonfuhrmann/mve
- mapMAP
    https://github.com/dthuerck/mapmap_cpu

Compilation ![Build Status](https://travis-ci.org/nmoehrle/mvs-texturing.svg)
--------------------------------------------------------------------------------

1.  `git clone https://github.com/nmoehrle/mvs-texturing.git`
2.  `cd mvs-texturing`
3.  `mkdir build && cd build && cmake ..`
4.  `make` (or `make -j` for parallel compilation)

If something goes wrong during compilation you should check the output of the
cmake step. CMake checks all dependencies and reports if anything is missing.

If you think that there is some problem with the build process on our side
please tell us.

If you are trying to compile this under windows (which should be possible but
we haven't checked it) and you feel like we should make minor fixes to support
this better, you can also tell us.


Execution
--------------------------------------------------------------------------------

As input our algorithm requires a triangulated 3D model and images that are
registered against this model. One way to obtain this is to:
*   import images, infer camera parameters, reconstruct depth maps and fuse these depth maps into a combined 3d model
    using the applications from the [Multi-View Environment](https://github.com/simonfuhrmann/mve).

By starting the application without any parameters and you will get a
description of the expected file formats and optional parameters.


Diagnosing Unseen Faces
--------------------------------------------------------------------------------

A face is *unseen* if every view is rejected as a texture source for it. Small
holes of unseen faces are filled by interpolating the surrounding colors, all
other unseen faces are removed from the result (unless `--keep_unseen_faces` is
given). To find out why faces are unseen, run:

```
texrecon --write_unseen_reasons IN_SCENE IN_MESH OUT_PREFIX
```

This prints a summary and writes two additional files:

*   `OUT_PREFIX_unseen_reasons.csv` - one line per unseen face with its center,
    the number of views rejected for each reason and the `last_reason`, i.e. the
    reason of the view that passed the most tests.
*   `OUT_PREFIX_unseen_reasons.ply` - the mesh with unseen faces colored by their
    `last_reason` and all other faces in light gray (stored as vertex colors).

For each view only the first failed test is recorded. The tests are, in order:

| Reason          | Color   | The view is rejected because...                                  |
|-----------------|---------|------------------------------------------------------------------|
| `backface`      | blue    | the face points away from the camera                             |
| `behind_camera` | purple  | the face center lies behind the camera                           |
| `degenerate`    | magenta | the face has no area and therefore no normal                     |
| `grazing_angle` | cyan    | the angle between face normal and viewing ray exceeds 75 degrees |
| `outside_image` | green   | a vertex projects outside of the image                           |
| `invalid_pixel` | brown   | a vertex projects into a black region connected to an image corner (e.g. from undistortion) |
| `occluded`      | red     | the mesh blocks the line of sight to a vertex                    |
| `zero_area`     | orange  | the projected face has (almost) no area                          |
| `no_gradient`   | yellow  | the projected face shows no texture (only with data term `gmi`)  |

Please note:

*   `face_id` refers to the mesh after duplicated faces have been removed and may
    differ from the index in `IN_MESH`. Use the face center to locate a face.
*   Degenerate faces have no visible surface in the PLY file. Display the
    vertices as points to find them.
*   The PLY file is meant for inspection only, its faces do not share vertices.
*   The files are not written if the data costs or the labeling are loaded from
    a file (`-D` or `-L`).


Troubleshooting
--------------------------------------------------------------------------------

When you encounter errors or unexpected behavior please make sure to switch
the build type to debug e.g. `cmake -DCMAKE_BUILD_TYPE=DEBUG ..`, recompile
and rerun the application. Because of the computational complexity the default
build type is RELWITHDEBINFO which enables optimization but also ignores
assertions. However, these assertions could give valuable insight in failure cases.


License, Patents and Citing
--------------------------------------------------------------------------------
Our software is licensed under the BSD 3-Clause license, for more details see
the LICENSE.txt file.

If you use our texturing code for research purposes, please cite our paper:
```
@inproceedings{Waechter2014Texturing,
  title    = {Let There Be Color! --- {L}arge-Scale Texturing of {3D} Reconstructions},
  author   = {Waechter, Michael and Moehrle, Nils and Goesele, Michael},
  booktitle= {Proceedings of the European Conference on Computer Vision},
  year     = {2014},
  publisher= {Springer},
}
```

Contact
--------------------------------------------------------------------------------
If you have trouble compiling or using this software, if you found a bug or if
you have an important feature request, please use the issue tracker of the [github repository
](https://github.com/nmoehrle/mvs-texturing).
