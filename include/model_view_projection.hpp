#ifndef MYMODELVIEWPROJECTION_HPP
#define MYMODELVIEWPROJECTION_HPP

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

/**
 * @brief Object holding transforms that moves an object's vertices as follows: local
 * space coordinates -> world coordinates -> camera coordinates -> clip coordinates.
 *
 * The last two coordinates are specified in terms of the position and orientation of
 * the camera, as well as the kind of projection it is using.
 *
 * glm matrices are binary compatible with the format expected in the shader, and so
 * they're used to represent each transform.
 *
 * `alignas` specifiers are used explicitly here so as to meet [Vulkan's alignment
 * requirements.](https://docs.vulkan.org/spec/latest/chapters/interfaces.html#interfaces-resources-layout)
 *
 */
struct ModelViewProjection {
    /**
     * @brief Matrix transforming vertices from their model-local coordinates
     * to their world-space coordinates.
     *
     */
    alignas(16) glm::mat4 mModel {};

    /**
     * @brief Matrix transforming vertices from their world-space coordinates to
     * their coordinates relative to the active camera in the scene.
     *
     * While this depends on the configuration of the projection matrix, the direction
     * that the camera considers "forward" is usually by convention taken to be the
     * -Z direction.
     *
     */
    alignas(16) glm::mat4 mView {};

    /**
     * @brief Matrix transforming vertices from their camera-relative coordinates to
     * their clip-space equivalents.
     *
     * Vertices that impact rendering will fall within left-right, near-far, and
     * top-bottom surfaces of the camera's clip shape.  This region is defined by
     * the fact that in the coordinates produced by the perspective division after
     * projection, _X_, _Y_ Є [-1, 1], and _Z_ Є [0, 1].
     *
     */
    alignas(16) glm::mat4 mProjection {};
};

#endif
