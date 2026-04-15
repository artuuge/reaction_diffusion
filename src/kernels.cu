#include "kernels.h"
#include <cuda_runtime.h>

// Kernel is not a part of public API, so it is not declared in the kernels header.
__global__ void kernel(float* in_r, float* in_g, float* in_b, float* out_r, float* out_g,
                       float* out_b, int n_rows, int n_cols, KernelParams p) {

    int block_sz = blockDim.x * blockDim.y; // 256 = 16 * 16

    // 1-pixel halo around the block area
    int tile_w = blockDim.x + 3; // use 19 = 16 + 3 in place of 18 = 16 + 2 (bank memory conflicts)
    int tile_h = blockDim.y + 2;
    int tile_sz = tile_w * tile_h; // 342 = 19 * 18, (324 = 18 * 18).

    extern __shared__ float rgb[];
    float* red = rgb;
    float* green = (float*)&rgb[tile_sz];
    float* blue = (float*)&rgb[2 * tile_sz];

    // The current thread idx within a block.
    int tid = threadIdx.x + blockDim.x * threadIdx.y; // 0, 1, ..., 255 = block_sz - 1

    // Identify the tasks for a current thread.
    // 256 threads get to fill a single location on the tile.
    // 68 = 324 - 256 threads get to fill two locations on the tile.
    for (int i = tid; i < tile_sz; i += block_sz) {

        // Local coordinates for the location i on the tile
        int lx = i % tile_w; // 0, 1, ..., 17, 18.
        int ly = i / tile_w; // 0, 1, ..., 17.

        // Fill in the functional area.
        if (lx < (blockDim.x + 2)) {

            // Every thread fills at least one point on the covering tile. This point
            // has local coordinates shifted by one from the current thread indices.

            // Reconstruct the global coordinates of a pixel which provides the data for
            // the current location on the tile.
            int gx = (lx - 1) + blockDim.x * blockIdx.x;
            int gy = (ly - 1) + blockDim.y * blockIdx.y;

            // Find the nearest valid pixel
            int clamped_x = max(0, min(n_cols - 1, gx));
            int clamped_y = max(0, min(n_rows - 1, gy));

            int pos = clamped_x + n_cols * clamped_y;
            red[i] = in_r[pos];
            green[i] = in_g[pos];
            blue[i] = in_b[pos];
        } else {
            // Explicitly zero out the padding column (column 19)
            // Ensure a deterministic behaviour of the kernel, and
            // exclude the flags from memory sanitizers.
            red[i] = 0.0f;
            green[i] = 0.0f;
            blue[i] = 0.0f;
        }
    }

    __syncthreads();

    int tx = threadIdx.x;
    int ty = threadIdx.y;

    // tile_w is 19 = 16 + 3, not 18 = 16 + 2.
    float laplacian_red =
        -3.0f * red[(tx + 1) + tile_w * (ty + 1)] +
        0.5f * (red[(tx + 0) + tile_w * (ty + 1)] + red[(tx + 2) + tile_w * (ty + 1)] +
                red[(tx + 1) + tile_w * (ty + 0)] + red[(tx + 1) + tile_w * (ty + 2)]) +
        0.25f * (red[(tx + 0) + tile_w * (ty + 0)] + red[(tx + 2) + tile_w * (ty + 0)] +
                 red[(tx + 0) + tile_w * (ty + 2)] + red[(tx + 2) + tile_w * (ty + 2)]);

    float laplacian_green =
        -3.0f * green[(tx + 1) + tile_w * (ty + 1)] +
        0.5f * (green[(tx + 0) + tile_w * (ty + 1)] + green[(tx + 2) + tile_w * (ty + 1)] +
                green[(tx + 1) + tile_w * (ty + 0)] + green[(tx + 1) + tile_w * (ty + 2)]) +
        0.25f * (green[(tx + 0) + tile_w * (ty + 0)] + green[(tx + 2) + tile_w * (ty + 0)] +
                 green[(tx + 0) + tile_w * (ty + 2)] + green[(tx + 2) + tile_w * (ty + 2)]);

    float laplacian_blue =
        -3.0f * blue[(tx + 1) + tile_w * (ty + 1)] +
        0.5f * (blue[(tx + 0) + tile_w * (ty + 1)] + blue[(tx + 2) + tile_w * (ty + 1)] +
                blue[(tx + 1) + tile_w * (ty + 0)] + blue[(tx + 1) + tile_w * (ty + 2)]) +
        0.25f * (blue[(tx + 0) + tile_w * (ty + 0)] + blue[(tx + 2) + tile_w * (ty + 0)] +
                 blue[(tx + 0) + tile_w * (ty + 2)] + blue[(tx + 2) + tile_w * (ty + 2)]);

    float a = red[(tx + 1) + tile_w * (ty + 1)];   // activator
    float b = green[(tx + 1) + tile_w * (ty + 1)]; // inhibitor
    float c = blue[(tx + 1) + tile_w * (ty + 1)];  // catalyst

    const float epsilon = p.time_scale;
    const float delta = p.inhibitor_speed;
    const float q = p.excitation_threshold;
    const float f = p.stoichiometry;
    const float dt = p.time_step;

    const float D_a = p.diff_activator;
    const float D_b = p.diff_inhibitor;
    const float D_c = p.diff_catalyst;

    float react_a = (q * b - a * b + a * (1 - a)) / epsilon;
    float react_b = (-q * b - a * b + f * c) / delta;
    float react_c = a - c;

    int gx = tx + blockDim.x * blockIdx.x;
    int gy = ty + blockDim.y * blockIdx.y;

    if (gx >= 0 && gx < n_cols && gy >= 0 && gy < n_rows) {
        int pos = gx + n_cols * gy;
        out_r[pos] = a + dt * (D_a * laplacian_red + react_a);
        out_g[pos] = b + dt * (D_b * laplacian_green + react_b);
        out_b[pos] = c + dt * (D_c * laplacian_blue + react_c);
    }
}

// Pass DeviceImage& to the host-side wrapper, unpack it when invoking the kernel.
void transform_image(const DeviceImage& in, DeviceImage& out, int rows, int cols, int block_x,
                     int block_y, int num_channels, const KernelParams& p) {

    dim3 block(block_x, block_y);
    dim3 grid((cols + block_x - 1) / block_x, (rows + block_y - 1) / block_y);

    // Use 1-pixel halo around the edge of the image, and extra padding along x-axis.
    int sharedMemBytes = (block_x + 3) * (block_y + 2) * num_channels * sizeof(float);

    // arguments: inputs --> outputs --> scalars
    kernel<<<grid, block, sharedMemBytes>>>(in.r, in.g, in.b, out.r, out.g, out.b, rows, cols, p);
}
