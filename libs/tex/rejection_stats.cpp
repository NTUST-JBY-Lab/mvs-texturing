/*
 * This software may be modified and distributed under the terms
 * of the BSD 3-Clause license. See the LICENSE.txt file for details.
 */

#include <cerrno>
#include <cstring>
#include <fstream>
#include <iostream>

#include <mve/mesh_io_ply.h>
#include <util/exception.h>

#include "rejection_stats.h"

TEX_NAMESPACE_BEGIN

static char const * const reason_names[NUM_REJECTION_REASONS] = {
    "backface", "behind_camera", "degenerate", "grazing_angle", "outside_image",
    "invalid_pixel", "occluded", "zero_area", "no_gradient"
};

struct ReasonColor {
    char const * name;
    unsigned char r, g, b;
};

static ReasonColor const reason_colors[NUM_REJECTION_REASONS] = {
    {"blue", 30, 80, 230},      /* backface */
    {"purple", 130, 50, 170},   /* behind_camera */
    {"magenta", 255, 0, 255},   /* degenerate */
    {"cyan", 0, 210, 230},      /* grazing_angle */
    {"green", 30, 160, 50},     /* outside_image */
    {"brown", 130, 80, 30},     /* invalid_pixel */
    {"red", 230, 25, 25},       /* occluded */
    {"orange", 255, 140, 0},    /* zero_area */
    {"yellow", 255, 235, 0}     /* no_gradient */
};

RejectionStats::RejectionStats(std::size_t num_faces) : counts(num_faces, Counts{}) {}

void
RejectionStats::add(std::size_t face_id, RejectionReason reason) {
    std::uint16_t & count = counts[face_id][reason];
    #pragma omp atomic
    ++count;
}

RejectionReason
RejectionStats::last_reason(std::size_t face_id) const {
    int reason = NUM_REJECTION_REASONS - 1;
    while (reason > 0 && counts[face_id][reason] == 0) --reason;
    return static_cast<RejectionReason>(reason);
}

void
RejectionStats::print_summary(std::vector<std::size_t> const & face_ids) const {
    std::array<std::size_t, NUM_REJECTION_REASONS> totals{};
    for (std::size_t face_id : face_ids) ++totals[last_reason(face_id)];

    std::cout << '\t' << face_ids.size() << " unseen faces by last reason:" << std::endl;
    for (int i = 0; i < NUM_REJECTION_REASONS; ++i) {
        std::cout << "\t\t" << reason_names[i] << ": " << totals[i]
            << " (" << reason_colors[i].name << ')' << std::endl;
    }
}

void
RejectionStats::save_to_file(std::vector<std::size_t> const & face_ids,
    mve::TriangleMesh::ConstPtr mesh, std::string const & filename) const {

    std::ofstream out(filename.c_str());
    if (!out.good())
        throw util::FileException(filename, std::strerror(errno));

    mve::TriangleMesh::FaceList const & faces = mesh->get_faces();
    mve::TriangleMesh::VertexList const & vertices = mesh->get_vertices();

    out << "face_id,center_x,center_y,center_z,last_reason";
    for (char const * name : reason_names) out << ',' << name;
    out << '\n';

    out.precision(9);
    for (std::size_t face_id : face_ids) {
        math::Vec3f const center = (vertices[faces[face_id * 3]]
            + vertices[faces[face_id * 3 + 1]]
            + vertices[faces[face_id * 3 + 2]]) / 3.0f;
        out << face_id << ',' << center[0] << ',' << center[1] << ',' << center[2]
            << ',' << reason_names[last_reason(face_id)];
        for (std::uint16_t count : counts[face_id]) out << ',' << count;
        out << '\n';
    }

    out.close();
    if (!out.good())
        throw util::FileException(filename, std::strerror(errno));
}

void
RejectionStats::save_colored_mesh(std::vector<std::size_t> const & face_ids,
    mve::TriangleMesh::ConstPtr mesh, std::string const & filename) const {

    mve::TriangleMesh::FaceList const & faces = mesh->get_faces();
    mve::TriangleMesh::VertexList const & vertices = mesh->get_vertices();

    mve::TriangleMesh::Ptr colored_mesh = mve::TriangleMesh::create();
    mve::TriangleMesh::FaceList & new_faces = colored_mesh->get_faces();
    mve::TriangleMesh::VertexList & new_vertices = colored_mesh->get_vertices();
    mve::TriangleMesh::ColorList & colors = colored_mesh->get_vertex_colors();

    new_faces.reserve(faces.size());
    new_vertices.reserve(faces.size());
    for (std::size_t i = 0; i < faces.size(); ++i) {
        new_faces.push_back(i);
        new_vertices.push_back(vertices[faces[i]]);
    }

    colors.resize(faces.size(), math::Vec4f(0.8f, 0.8f, 0.8f, 1.0f));
    for (std::size_t face_id : face_ids) {
        ReasonColor const & c = reason_colors[last_reason(face_id)];
        math::Vec4f const color(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1.0f);
        for (std::size_t j = 0; j < 3; ++j) colors[face_id * 3 + j] = color;
    }

    std::cout << '\t';
    mve::geom::save_ply_mesh(colored_mesh, filename);
}

TEX_NAMESPACE_END
