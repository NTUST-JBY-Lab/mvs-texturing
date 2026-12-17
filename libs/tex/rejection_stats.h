/*
 * This software may be modified and distributed under the terms
 * of the BSD 3-Clause license. See the LICENSE.txt file for details.
 */

#ifndef TEX_REJECTIONSTATS_HEADER
#define TEX_REJECTIONSTATS_HEADER

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "mve/mesh.h"

#include "defines.h"

TEX_NAMESPACE_BEGIN

/**
 * Reasons why a view is rejected as candidate for a face,
 * in the order in which calculate_data_costs tests them.
 */
enum RejectionReason {
    REJECTION_BACKFACE = 0,   /* Face points away from the camera. */
    REJECTION_BEHIND_CAMERA,  /* Face center lies behind the camera. */
    REJECTION_DEGENERATE,     /* Face has no area and hence no normal. */
    REJECTION_GRAZING_ANGLE,  /* Angle between normal and viewing ray is too large. */
    REJECTION_OUTSIDE_IMAGE,  /* A vertex projects outside of the image. */
    REJECTION_INVALID_PIXEL,  /* A vertex projects into the masked (black) border. */
    REJECTION_OCCLUDED,       /* A vertex is occluded by the mesh. */
    REJECTION_ZERO_AREA,      /* The projection has (almost) no area. */
    REJECTION_NO_GRADIENT,    /* The projection has no texture (GMI only). */
    NUM_REJECTION_REASONS
};

/** Counts for each face how many views were rejected for which reason. */
class RejectionStats {
    private:
        typedef std::array<std::uint16_t, NUM_REJECTION_REASONS> Counts;
        std::vector<Counts> counts;

    public:
        explicit RejectionStats(std::size_t num_faces);

        /** Records one rejected view - may be called concurrently. */
        void add(std::size_t face_id, RejectionReason reason);

        /**
         * Returns the reason of the view that passed the most tests,
         * i.e. what prevented the face from being seen in its best view.
         */
        RejectionReason last_reason(std::size_t face_id) const;

        /** Prints how many of the given faces have which last reason. */
        void print_summary(std::vector<std::size_t> const & face_ids) const;

        /**
         * Writes one line for each of the given faces.
         * @throws util::FileException
         */
        void save_to_file(std::vector<std::size_t> const & face_ids,
            mve::TriangleMesh::ConstPtr mesh, std::string const & filename) const;

        /**
         * Writes the mesh as PLY file with the given (unseen) faces colored
         * by their last reason and all other faces in gray. Vertices are
         * duplicated per face so that vertex colors do not bleed.
         * @throws util::FileException
         */
        void save_colored_mesh(std::vector<std::size_t> const & face_ids,
            mve::TriangleMesh::ConstPtr mesh, std::string const & filename) const;
};

TEX_NAMESPACE_END

#endif /* TEX_REJECTIONSTATS_HEADER */
