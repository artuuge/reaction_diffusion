#include "kernels.h"
#include <cuda_runtime.h>

// Kernel is not a part of public API, so it is not declared in the kernels header.
__global__ void kernel(float* in_r, float* in_g, float* in_b, float* out_r, float* out_g,
                       float* out_b, int n_rows, int n_cols, KernelParams p) {

    int col = threadIdx.x + blockDim.x * blockIdx.x;
    int row = threadIdx.y + blockDim.y * blockIdx.y;

    int pos = col + row * n_cols;

    if (col < n_cols && row < n_rows) {
        float activ = in_r[pos]; // activator (red channel)
        float inhib = in_g[pos]; // inhibitor (green channel)
        float cat = in_b[pos];   // catalyst (blue channel)

        // kinetic parameters
        const float epsilon = p.time_scale;
        const float delta = p.inhibitor_speed;
        const float q = p.excitation_threshold;
        const float f = p.stoichiometry;

        const float dt = p.time_step;

        // diffusion coefficients
        const float D_activ = p.diff_activator;
        const float D_inhib = p.diff_inhibitor;
        const float D_cat = p.diff_catalyst;

        float react_activ = (q * inhib - activ * inhib + activ * (1 - activ)) / epsilon;
        float react_inhib = (-q * inhib - activ * inhib + f * cat) / delta;
        float react_cat = activ - cat;

        // Red channel: activator
        float center_activ = in_r[pos];
        float up_activ = (row > 0) ? in_r[pos - n_cols] : center_activ;
        float down_activ = (row < n_rows - 1) ? in_r[pos + n_cols] : center_activ;
        float left_activ = (col > 0) ? in_r[pos - 1] : center_activ;
        float right_activ = (col < n_cols - 1) ? in_r[pos + 1] : center_activ;
        float laplacian_activ =
            -4.f * center_activ + up_activ + down_activ + left_activ + right_activ;

        // Green channel: inhibitor
        float center_inhib = in_g[pos];
        float up_inhib = (row > 0) ? in_g[pos - n_cols] : center_inhib;
        float down_inhib = (row < n_rows - 1) ? in_g[pos + n_cols] : center_inhib;
        float left_inhib = (col > 0) ? in_g[pos - 1] : center_inhib;
        float right_inhib = (col < n_cols - 1) ? in_g[pos + 1] : center_inhib;
        float laplacian_inhib =
            -4.f * center_inhib + up_inhib + down_inhib + left_inhib + right_inhib;

        // Blue channel: catalyst
        float center_cat = in_b[pos];
        float up_cat = (row > 0) ? in_b[pos - n_cols] : center_cat;
        float down_cat = (row < n_rows - 1) ? in_b[pos + n_cols] : center_cat;
        float left_cat = (col > 0) ? in_b[pos - 1] : center_cat;
        float right_cat = (col < n_cols - 1) ? in_b[pos + 1] : center_cat;
        float laplacian_cat = -4.f * center_cat + up_cat + down_cat + left_cat + right_cat;

        out_r[pos] = in_r[pos] + dt * (D_activ * laplacian_activ + react_activ);
        out_g[pos] = in_g[pos] + dt * (D_inhib * laplacian_inhib + react_inhib);
        out_b[pos] = in_b[pos] + dt * (D_cat * laplacian_cat + react_cat);
    }
}

// Pass DeviceImage& to the host-side wrapper
void transform_image(const DeviceImage& in, DeviceImage& out, int rows, int cols, int block_x,
                     int block_y, const KernelParams& p) {

    dim3 block(block_x, block_y);
    dim3 grid((cols + block_x - 1) / block_x, (rows + block_y - 1) / block_y);

    // arguments: inputs --> outputs --> scalars
    kernel<<<grid, block>>>(in.r, in.g, in.b, out.r, out.g, out.b, rows, cols, p);
}
