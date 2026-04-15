# Belousov-Zhabotinsky Reaction-Diffusion Patterns

## Purpose of the Project

A simple CUDA kernel to convert an RGB image into a video which mimics Belousov-Zhabotinsky chemical reaction.

## Overview and Motivation

Belousov-Zhabotinsky reaction is an example of an autocatalytic chemical reaction which has a very beautiful and a rather counter-intuitive property of forming the so-called *dissipative structures* in a shape of moving macroscopic spiral-like patterns. A realistic model of all the processes involved in this reaction would require around 20 independent variables, but a simplified case can be explored with 3, or even 2 variables.

The model with 3 variables goes under a name of *Oregonator* in the research literature. The variables mentioned are termed *activator*, *inhibitor*, and *catalyst*.

The idea of the project is to take an RGB image, and to formally perceive the red, green, and blue channels as these three variables. The chemical system is observed in a *Petri dish*, that is in 2D. One would be able to take any colored picture and apply to it the equations describing the evolution of the concentrations of the chemical compounds. This would define how the RGB values vary in time and it is therefore expected that this could produce spiral waves transforming the original image.

## The Mathematical Model

The *Oregonator* model is described by a system of three partial differential equations:

$$
\frac{\partial a}{\partial t} =
D_1 \Delta a + \frac{1}{\varepsilon} [q b - a b + a (1 - a)]
$$

$$
\frac{\partial b}{\partial t} =
D_2 \Delta b + \frac{1}{\delta} [-q b - a b + f c]
$$

$$
\frac{\partial c}{\partial t} =
D_3 \Delta c + [a - c]
$$

where $a$, $b$, and $c$, are the concentrations of an activator, an inhibitor, and a catalyst, respectively; the parameters $\varepsilon$, $\delta$, $q$, and $f$, are positive real values defining the kinetics of the model, and $D_1$, $D_2$, $D_3$ are diffusion coefficients; $t$ is time, and $\Delta$ is the *Laplacian* defined as a sum of second partial derivatives in space coordinates $(x, y)$:

$$
\Delta = \frac{\partial^2}{\partial x^2} + \frac{\partial^2}{\partial y^2}
$$

This kind of system of PDEs is naturally modelled on a CUDA parallel computing hardware. The kinetic part is a non-linear point-wise transformation given by polynomial functions in three variables $a$, $b$, and $c$. In case of digital images, the approximating grid of a space of points $(x, y)$ corresponds to pixels $(i, j)$.

The computation of a Laplacian is also naturally parallelized. For an abstract function $u$ evaluated at a pixel $(i, j)$ in the bulk of an image, one needs to compute a stencil in a neighbourhood of radius $d$ for each point:

$$
\Delta u \approx \sum_{k, s = 0, \pm 1, ... \pm d} w_{k, s} u(i + k, j + s),
$$
where $w_{k, s}$ are some coefficients.
Replace $u$ with $a$, $b$, or $c$. The time derivative can be approximated by a difference of values at time $t$ and $t + dt$ divided by $dt$, and there is an additional choice of a strategy on how to handle the values on the boundary. In the current implementation one takes the *zero-gradient* boundary conditions.

## The Implementation

There is no guarantee that the values $a$, $b$, and $c$, of activator, inhibitor, and catalyst, remain bounded within a segment $[0, 1]$. For this reason, an additional care needs to be taken to periodically normalize $a$, $b$, and $c$, so that in the final result they can be rescaled and reinterpreted as three RGB channels with values in [0, 255].

There is a ```Makefile```. Change to the project directory:
```
.
├── build
├── data
│   └── lena.png
├── Makefile
├── media
├── output
├── README.md
└── src
    ├── config.cpp
    ├── config.h
    ├── cuda_utils.h
    ├── image.cpp
    ├── image.h
    ├── kernels.cu
    ├── kernels.h
    ├── main.cpp
    ├── pipeline.cpp
    └── pipeline.h
```
Run:
```
make clean
make all
make run
make video
```
The first command removes all artefacts from ```output/```, ```media/```, and ```build/``` directories. The second command builds an executable ```cuda_demo``` and puts it into ```build/``` directory. The third command runs the executable which is going to pick up a ```.png``` file in ```data/``` directory and generate many ```.png``` files in ```output/``` directory, one per time frame. Finally, the fourth command is going to assemble the multitude of ```output/*.png``` files into a single ```media/out.mp4``` movie.

## Dependencies

It is possible that ```Makefile``` is going to require some adjustment depending on the CUDA setup on the host system. Pay attention to ```NVHPC``` and ```CFLAGS``` variables to ensure the correct paths that match the resource. The current code has been tested on Ubuntu with the following components installed:
- NVIDIA HPC SDK (nvcc)
- CUDA Toolkit
- OpenCV (core, imgcodecs, imgproc)
- FFmpeg

## Command Line Arguments

The main computation is done upon execution of ```make run```. This is equivalent to executing a binary with the following arguments assigned to reasonable defaults:
```
build/cuda_demo \
    --input data/lena.png \
    --tmp ./tmp \
    --output ./output \
    --block_x 16 \
    --block_y 16 \
    --num_channels 3 \
    --time_scale 0.05 \
    --inhibitor_speed 0.005 \
    --excitation_threshold 0.001 \
    --stoichiometry 1.0 \
    --diff_activator 20.0 \
    --diff_inhibitor 5.0 \
    --diff_catalyst 0.1 \
    --time_step 0.0001 \
    --iters_per_frame 200 \
    --num_frames 1000
```

There is no need to supply all of them explicitly, only the ones that need to be overridden. Note that the interface does not accept ```=``` sign. The meaning of the parameters is as follows:
- `input`: path to the input file
- `tmp`: temporary directory
- `output`: output directory
- `block_x`: kernel launch parameter for the block x dimension
- `block_y`: kernel launch parameter fo the block y dimension
- `num_channels`: numbers of color channels
- `time_scale`: the parameter epsilon
- `inhibitor_speed`: the parameter delta
- `excitation_threshold`: the parameter q
- `stoichiometry`: the parameter f
- `diff_activator`: diffusion coefficient D1 for the activator
- `diff_inhibitor`: diffusion coefficient D2 for the inhibitor
- `diff_catalyst`: diffusion coefficient D3 for the catalyst
- `time_step`: the parameter dt used in the discrete approximation of the model
- `iters_per_frame`: number of dt steps performed to compute the next frame
- `num_frames`: number of frames produced for the movie

Additional comments about technical details of the implementation are provided in the code itself. Most likely one would wish to try out the Belousov-Zhabotinsky transformation on one's own pictures,
```
make run ARGS="--input path/to/my/file.png"
```
Pay attention that the presence of the wave effects is quite sensitive to the kinetic parameters ($\varepsilon, \delta, q, f$) of the model, so to keep the effect do not deviate too far from the default values.