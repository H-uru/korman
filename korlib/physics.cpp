/* This file is part of Korman.
 *
 * Korman is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Korman is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Korman.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "korlib.h"

#include <cstring>
#include <type_traits>

#include "PyHSPlasma.h"
#include <Math/hsGeometry3.h>
#include <PRP/Physics/plGenericPhysical.h>

// ============================================================================

static_assert(sizeof(hsVector3) == sizeof(float) * 3);
static_assert(std::is_trivially_copyable_v<hsVector3>);

// ============================================================================

static int IConvertVectorBuffer(PyObject* obj, void* buf) {
    PyBufferRef& view = *((PyBufferRef*)buf);
    if (PyObject_GetBuffer(obj, view.get(), PyBUF_C_CONTIGUOUS | PyBUF_FORMAT) < 0)
        return 0;

    if (strcmp(view->format, "f") != 0) {
        PyErr_Format(
            PyExc_ValueError,
            "vertex buffer should use format code 'f', not '%s'",
            view->format
        );
        return 0;
    }
    if (view->itemsize != sizeof(float)) {
        PyErr_Format(
            PyExc_ValueError,
            "vertex buffer items should be %zu bytes, not %zi",
            sizeof(float),
            view->itemsize
        );
        return 0;
    }
    if (view->ndim != 2) {
        PyErr_Format(
            PyExc_ValueError,
            "vertex buffer should be 2 dimensions, not %i dimensions",
            view->ndim
        );
        return 0;
    }
    if (view->shape[1] != 3) {
        PyErr_Format(
            PyExc_ValueError,
            "vertex buffer should have shape (N, 3), not (N, %zi)",
            view->shape[1]
        );
        return 0;
    }
    return 1;
}

static int IConvertIndexBuffer(PyObject* obj, void* buf) {
    PyBufferRef& view = *((PyBufferRef*)buf);
    if (PyObject_GetBuffer(obj, view.get(), PyBUF_C_CONTIGUOUS | PyBUF_FORMAT) < 0)
        return 0;
    if (*view->format && strchr("IL", *view->format) == nullptr) {
        PyErr_Format(
            PyExc_ValueError,
            "index buffer should use format code 'I' or 'L', not '%s'",
            view->format
        );
        return 0;
    }
    if (view->itemsize != sizeof(uint32_t)) {
        PyErr_Format(
            PyExc_ValueError,
            "index buffer items should be %zu bytes, not %zi",
            sizeof(uint32_t),
            view->itemsize
        );
        return 0;
    }
    if (view->ndim != 2) {
        PyErr_Format(
            PyExc_ValueError,
            "index buffer should be 2 dimensions, not %i dimensions",
            view->ndim
        );
        return 0;
    }
    if (view->shape[1] != 3) {
        PyErr_Format(
            PyExc_ValueError,
            "index buffer should have shape (N, 3), not (N, %zi)",
            view->shape[1]
        );
        return 0;
    }
    return 1;
}

// ============================================================================

static PyObject* stuff_box_bounds(PyObject*, PyObject* args) {
    pyGenericPhysical* phys;
    PyBufferRef view;
    if (!PyArg_ParseTuple(
        args,
        "O!O&:stuff_box_bounds",
        pyGenericPhysical_Type, &phys,
        IConvertVectorBuffer, &view
    ))
        return nullptr;

    phys->fThis->calcBoxBounds(view->shape[0], (hsVector3*)view->buf);
    Py_RETURN_NONE;
}

static PyObject* stuff_sphere_bounds(PyObject*, PyObject* args) {
    pyGenericPhysical* phys;
    PyBufferRef view;
    if (!PyArg_ParseTuple(
        args,
        "O!O&:stuff_sphere_bounds",
        pyGenericPhysical_Type, &phys,
        IConvertVectorBuffer, &view
    ))
        return nullptr;

    phys->fThis->calcSphereBounds(view->shape[0], (hsVector3*)view->buf);
    Py_RETURN_NONE;
}

static PyObject* stuff_triangle_bounds(PyObject*, PyObject* args) {
    pyGenericPhysical* phys;
    PyBufferRef vertices;
    PyBufferRef indices;
    if (!PyArg_ParseTuple(
        args,
        "O!O&O&:stuff_triangle_bounds",
        pyGenericPhysical_Type, &phys,
        IConvertVectorBuffer, &vertices,
        IConvertIndexBuffer, &indices
    ))
        return nullptr;

    // Quick sanity check: make sure they aren't stuffing invalid indices.
    uint32_t* idxp = (uint32_t*)indices->buf;
    uint32_t* endp = (uint32_t*)indices->buf + (indices->shape[0] * indices->shape[1]);
    while (idxp < endp) {
        if (*idxp >= vertices->shape[0]) {
            PyErr_Format(
                PyExc_ValueError,
                "index buffer references vertex %u, but vertex buffer has only %zi vertices",
                *idxp,
                vertices->shape[0]
            );
            return nullptr;
        }
        ++idxp;
    }

    // Accepts number of vertices, not number of channels.
    phys->fThis->setVerts(vertices->shape[0], (hsVector3*)vertices->buf);

    // Accepts number of indices, not triangles.
    phys->fThis->setIndices(
        indices->shape[0] * indices->shape[1],
        (uint32_t*)indices->buf
    );
    Py_RETURN_NONE;
}

// ============================================================================

KORLIB_FUNCTION_VARARGS(stuff_box_bounds)
KORLIB_FUNCTION_VARARGS(stuff_sphere_bounds)
KORLIB_FUNCTION_VARARGS(stuff_triangle_bounds)
