/*
 * Copyright (C) 2026 Microsoft / Neverball authors / Jānis Rūcis
 *
 * NEVERBALL is  free software; you can redistribute  it and/or modify
 * it under the  terms of the GNU General  Public License as published
 * by the Free  Software Foundation; either version 2  of the License,
 * or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT  ANY  WARRANTY;  without   even  the  implied  warranty  of
 * MERCHANTABILITY or  FITNESS FOR A PARTICULAR PURPOSE.   See the GNU
 * General Public License for more details.
 */

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "glext.h"
#include "vec3.h"
#include "geom.h"
#include "image.h"
#include "base_image.h"
#include "config.h"
#include "base_config.h"
#include "lang.h"
#include "log.h"

#if NB_HAVE_PB_BOTH==1
#include "solid_chkp.h"
#endif
#include "solid_draw.h"
#include "solid_all.h"

#if _DEBUG && _MSC_VER
#ifndef _CRTDBG_MAP_ALLOC
#pragma message(__FILE__": Missing _CRT_MAP_ALLOC, recreate: _CRTDBG_MAP_ALLOC + crtdbg.h")
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif
#endif

/*---------------------------------------------------------------------------*/

/*
 * Included and excluded material flags for each rendering pass.
 */

static const struct
{
    int in;
    int ex;
} passes[PASS_MAX] = {
    { 0,                       M_REFLECTIVE | M_TRANSPARENT | M_DECAL | M_PARTICLE },
    { M_DECAL,                 M_REFLECTIVE | M_TRANSPARENT | M_PARTICLE },
    { M_DECAL | M_TRANSPARENT, M_REFLECTIVE | M_PARTICLE },
    { M_TRANSPARENT,           M_REFLECTIVE | M_DECAL | M_PARTICLE },
    { M_REFLECTIVE,            M_PARTICLE }
};

/*---------------------------------------------------------------------------*/

static void sol_transform(const struct s_vary *vary,
                          const struct v_body *bp, int ui)
{
    float a;
    float e[4];
    float p[3];
    float v[3];

    /* Apply the body position and rotation to the model-view matrix. */

    sol_body_p(p, vary, bp->mi, 0.0f);
    sol_body_e(e, vary, bp->mj, 0.0f);

    q_as_axisangle(e, v, &a);

    if (!(p[0] == 0 && p[1] == 0 && p[2] == 0))
        glTranslatef(p[0], p[1], p[2]);

    if (!((v[0] == 0 && v[1] == 0 && v[2] == 0) || a == 0))
        glRotatef(V_DEG(a), v[0], v[1], v[2]);

    /* Apply the shadow transform to the texture matrix. */

    if (ui >= 0 && ui < vary->uc && vary->uv[ui].r > 0.0f)
    {
        struct v_ball *up = vary->uv + ui;

        if (tex_env_stage(TEX_STAGE_SHADOW))
        {
            glMatrixMode(GL_TEXTURE);
            {
                float k = 0.25f / up->r;

                glLoadIdentity();

                /* Center the shadow texture on the ball. */

                glTranslatef(0.5f, 0.5f, 0.0f);

                /* Transform ball XZ position to ST texture coordinate. */

                glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);

                /* Scale the shadow texture to the radius of the ball. */

                glScalef(k, k, k);

                /* Move the shadow texture under the ball. */

                glTranslatef(-up->p[0], -up->p[1], -up->p[2]);

                /* Apply the body position and rotation. */

                glTranslatef(p[0], p[1], p[2]);
                glRotatef(V_DEG(a), v[0], v[1], v[2]);

                /* Vertically center clipper texture on ball position. */

                if (tex_env_stage(TEX_STAGE_CLIP))
                {
                    glLoadIdentity();
                    glTranslatef(p[0] - up->p[0],
                                 p[1] - up->p[1] + 0.5f,
                                 p[2] - up->p[2]);
                    glRotatef(V_DEG(a), v[0], v[1], v[2]);

                }
            }
            glMatrixMode(GL_MODELVIEW);

            tex_env_stage(TEX_STAGE_TEXTURE);
        }
    }
}

/*---------------------------------------------------------------------------*/

static void sol_load_bill(struct s_draw *draw)
{
    static const GLfloat data[] = {
        0.0f,  0.0f, -0.5f,  0.0f,
        1.0f,  0.0f,  0.5f,  0.0f,
        0.0f,  1.0f, -0.5f,  1.0f,
        1.0f,  1.0f,  0.5f,  1.0f,

        0.0f,  0.0f, -0.5f, -0.5f,
        1.0f,  0.0f,  0.5f, -0.5f,
        0.0f,  1.0f, -0.5f,  0.5f,
        1.0f,  1.0f,  0.5f,  0.5f,
    };

    /* Initialize a vertex buffer object for billboard drawing. */

    glGenBuffers_(1,              &draw->bill);
    glBindBuffer_(GL_ARRAY_BUFFER, draw->bill);
    glBufferData_(GL_ARRAY_BUFFER, sizeof (data), data, GL_STATIC_DRAW);
    glBindBuffer_(GL_ARRAY_BUFFER, 0);
}

static void sol_free_bill(struct s_draw *draw)
{
    glDeleteBuffers_(1, &draw->bill);
}

static void sol_draw_bill(GLboolean edge)
{
    glDrawArrays(GL_TRIANGLE_STRIP, edge ? 0 : 4, 4);
}

/*---------------------------------------------------------------------------*/

/* NOTE: The state management here presumes that billboard rendering is      */
/* NESTED within a wider SOL/SOLX rendering process. That is: r_draw_enable  */
/* has been called and r_draw_disable will be called in the future.          */
/* Thus the "default" VBO state retained by billboard rendering is the       */
/* state appropriate for normal SOL/SOLX rendering.                          */

static void sol_bill_enable(const struct s_draw *draw)
{
    const size_t s = sizeof (GLfloat);

    glBindBuffer_(GL_ARRAY_BUFFER, draw->bill);
    glDisableClientState(GL_NORMAL_ARRAY);

    glTexCoordPointer(2, GL_FLOAT, s * 4, (GLvoid *) (    0));
    glVertexPointer  (2, GL_FLOAT, s * 4, (GLvoid *) (s * 2));
}

static void sol_bill_disable(void)
{
    glEnableClientState(GL_NORMAL_ARRAY);
    glBindBuffer_(GL_ARRAY_BUFFER, 0);
}

/*---------------------------------------------------------------------------*/

static int sol_test_mtrl(int mi, int p)
{
    const struct mtrl *mp = mtrl_get(mi);

    if (!mp)
        return 0;

    /* Test whether the material flags match inclusion rules. */

    return mp && ((mp->base.fl & passes[p].in) == passes[p].in &&
                  (mp->base.fl & passes[p].ex) == 0);
}

/*---------------------------------------------------------------------------*/

static int sol_count_geom(const struct s_base *base, int g0, int gc, int mi)
{
    int gi, c = 0;

    /* The arguments g0 and gc specify a range of the index array. These     */
    /* indices refer to geoms. Determine how many of these geoms use the     */
    /* given material                                                        */

    for (gi = 0; gi < gc; gi++)
    {
        if (g0 + gi < 0 || g0 + gi >= base->ic)
        {
            log_errorf("Geom vertex index out of bounds!: Current: %d\n", g0 + gi);
            continue;
        }

        if (base->iv[g0 + gi] < 0 || base->iv[g0 + gi] >= base->gc)
        {
            log_errorf("Geom index out of bounds!: Current: %d\n", base->iv[g0 + gi]);
            continue;
        }

        if (base->gv) {
            if (base->gv[base->iv[g0 + gi]].mi == mi)
                c++;
        } else
            log_errorf("base->gv returned NULL!\n");
    }

    return c;
}

static int sol_count_body(const struct b_body *bp,
                          const struct s_base *base, int mi)
{
    int li, c = 0;

    /* Particle meshes are rendered as billboards, not mesh VBOs. */

    if (base->mv[mi].fl & M_PARTICLE)
        return 0;

    /* Count all lump geoms with the given material. */

    for (li = 0; li < bp->lc; li++)
        if (base->lv) {
            if (bp->l0 + li < 0 || bp->l0 + li >= base->lc)
            {
                log_errorf("Lump index out of bounds!: Current: %d\n", bp->l0 + li);
                continue;
            }

            c += sol_count_geom(base, base->lv[bp->l0 + li].g0,
                                      base->lv[bp->l0 + li].gc, mi);
        } else
            log_errorf("base->lv returned NULL!\n");

    /* Count all body geoms with the given material. */

    c += sol_count_geom(base, bp->g0, bp->gc, mi);

    return c;
}

static int sol_count_mesh(const struct d_body *bp, int p)
{
    int mi, c = 0;

    /* Count the body meshes matching the given material flags. */

    for (mi = 0; mi < bp->mc; ++mi)
        if (bp->mv)
        {
            if (sol_test_mtrl(bp->mv[mi].mtrl, p))
                c++;
        } else
            log_errorf("bp->mv returned NULL!\n");

    return c;
}

/*---------------------------------------------------------------------------*/

static void sol_mesh_vert(struct d_vert *vp,
                          const struct s_base *base, int oi)
{
    if (!base->tv || !base->sv || !base->vv ||
        !base->ov)
        return;

    if (oi < 0 || oi >= base->oc)
    {
        log_errorf("Offset index out of bounds!: Current: %d\n", oi);
        return;
    }

    /* Gather all vertex attributes for the given offs. */

    const struct b_texc *tq = base->tv + base->ov[oi].ti;
    const struct b_side *sq = base->sv + base->ov[oi].si;
    const struct b_vert *vq = base->vv + base->ov[oi].vi;

    vp->p[0] = vq->p[0];
    vp->p[1] = vq->p[1];
    vp->p[2] = vq->p[2];

    vp->n[0] = sq->n[0];
    vp->n[1] = sq->n[1];
    vp->n[2] = sq->n[2];

    vp->t[0] = tq->u[0];
    vp->t[1] = tq->u[1];
}

static void sol_mesh_geom(struct d_vert *vv,   int *vn,
                          struct d_geom *gv,   int *gn,
                          const struct s_base *base, int *iv,
                          int g0, int gc,
                          int mi, struct d_mesh *mp)
{
    int gi;

    /* Insert all geoms with material mi into the vertex and element data. */

    for (gi = 0; gi < gc; gi++)
    {
        if (!base->gv || !base->iv)
            continue;

        if (g0 + gi < 0 || g0 + gi >= base->ic)
        {
            log_errorf("Geom vertex index out of bounds!: Current: %d\n", g0 + gi);
            continue;
        }

        if (base->iv[g0 + gi] < 0 || base->iv[g0 + gi] >= base->gc)
        {
            log_errorf("Geom index out of bounds!: Current: %d\n", base->iv[g0 + gi]);
            continue;
        }

        const struct b_geom *gq = base->gv + base->iv[g0 + gi];

        if (gq->mi == mi)
        {
            /* Insert a d_vert into the VBO data for each referenced b_off. */

            if (gq->oi > -1)
            {
                if (iv[gq->oi] == -1)
                {
                    iv[gq->oi] = *vn;
                    sol_mesh_vert(vv + (*vn)++, base, gq->oi);
                }
            }
            else iv[gq->oi] = -1;
            if (gq->oj > -1)
            {
                if (iv[gq->oj] == -1)
                {
                    iv[gq->oj] = *vn;
                    sol_mesh_vert(vv + (*vn)++, base, gq->oj);
                }
            }
            else iv[gq->oj] = -1;
            if (gq->ok > -1)
            {
                if (iv[gq->ok] == -1)
                {
                    iv[gq->ok] = *vn;
                    sol_mesh_vert(vv + (*vn)++, base, gq->ok);
                }
            }
            else iv[gq->ok] = -1;

            /* Populate the EBO data using remapped b_off indices. */

            gv[*gn].i = iv[gq->oi];
            gv[*gn].j = iv[gq->oj];
            gv[*gn].k = iv[gq->ok];

            (*gn)++;
        }
    }
}

static int sol_load_mesh(struct d_mesh *mp,
                         const struct b_body *bp,
                         const struct s_draw *draw, int mi)
{
    struct d_vert *vv = 0;
    struct d_geom *gv = 0;
    int           *iv = 0;

    int oc = draw->base->oc;
    int vn = 0;
    int gn = 0;

    const int gc = sol_count_body(bp, draw->base, mi);

    /* Get temporary storage for vertex and element array creation. */

    if ((vv = (struct d_vert *) calloc(oc, sizeof (*vv))) &&
        (gv = (struct d_geom *) calloc(gc, sizeof (*gv))) &&
        (iv = (int           *) calloc(oc, sizeof (int))))
    {
        int li, i;

        /* Initialize the index remapping. */

        for (i = 0; i < oc; ++i) iv[i] = -1;

        /* Include all matching lump geoms in the arrays. */

        for (li = 0; li < bp->lc; li++) {
            if (bp->l0 + li < 0 || bp->l0 + li >= draw->base->lc) {
                log_errorf("Lump index out of bounds!: Current: %d\n", bp->l0 + li);
                continue;
            }

            if (draw->base->lv)
                sol_mesh_geom(vv, &vn, gv, &gn, draw->base, iv,
                              draw->base->lv[bp->l0 + li].g0,
                              draw->base->lv[bp->l0 + li].gc, mi, mp);
            else log_errorf("draw->base->lv returned NULL!\n");
        }

        /* Include all matching body geoms in the arrays. */

        sol_mesh_geom(vv, &vn, gv, &gn, draw->base, iv, bp->g0, bp->gc, mi, mp);

        /* HACK: Just before rendering. */

        int curr_size_vbo = 0,
            curr_size_ebo = 0,
            expected_size_vbo = vn * sizeof (*vv),
            expected_size_ebo = gn * sizeof (*gv);

        /* Initialize buffer objects for all data. */

        glGenBuffers_(1,                      &mp->vbo);
        glBindBuffer_(GL_ARRAY_BUFFER,         mp->vbo);
        glBufferData_(GL_ARRAY_BUFFER,         expected_size_vbo, vv,
                      GL_STATIC_DRAW);

        glGetBufferParameteriv_(GL_ARRAY_BUFFER,
                                GL_BUFFER_SIZE, &curr_size_vbo);

        glBindBuffer_(GL_ARRAY_BUFFER,         0);

        glGenBuffers_(1,                      &mp->ebo);
        glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, mp->ebo);
        glBufferData_(GL_ELEMENT_ARRAY_BUFFER, expected_size_ebo, gv,
                      GL_STATIC_DRAW);

        glGetBufferParameteriv_(GL_ELEMENT_ARRAY_BUFFER,
                                GL_BUFFER_SIZE, &curr_size_ebo);

        glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, 0);

        if (curr_size_vbo != expected_size_vbo)
            log_errorf("Mismatched VBO data size!: %d -> %d\n", curr_size_vbo, expected_size_vbo);
        if (curr_size_ebo != expected_size_ebo)
            log_errorf("Mismatched EBO data size!: %d -> %d\n", curr_size_ebo, expected_size_ebo);

        if (curr_size_vbo != expected_size_vbo ||
            curr_size_ebo != expected_size_ebo) {
            if (iv) { free(iv); iv = NULL; }
            if (gv) { free(gv); gv = NULL; }
            if (vv) { free(vv); vv = NULL; }

            return 0;
        }

        /* Note cached material index. */

        mp->mtrl = draw->base->mtrls[mi];

        mp->ebc = gn * 3;
        mp->vbc = vn;
    } else {
        if (iv) { free(iv); iv = NULL; }
        if (gv) { free(gv); gv = NULL; }
        if (vv) { free(vv); vv = NULL; }

        return 0;
    }

    free(iv); iv = NULL;
    free(gv); gv = NULL;
    free(vv); vv = NULL;

    return 1;
}

static void sol_free_mesh(struct d_mesh *mp)
{
    glDeleteBuffers_(1, &mp->ebo);
    glDeleteBuffers_(1, &mp->vbo);
}

static void sol_draw_mesh(const struct d_mesh *mp,
                          struct s_rend *rend, int p)
{
    /* If this mesh has material matching the given flags... */

    if (sol_test_mtrl(mp->mtrl, p))
    {
        const size_t s = sizeof (struct d_vert);
        const GLenum T = GL_FLOAT;

        /* Apply the material state. */

        r_apply_mtrl(rend, mp->mtrl);

        /* Bind the mesh data. */

        glBindBuffer_(GL_ARRAY_BUFFER,         mp->vbo);
        glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, mp->ebo);

        glVertexPointer  (3, T, s, (GLvoid *) offsetof (struct d_vert, p));
        glNormalPointer  (   T, s, (GLvoid *) offsetof (struct d_vert, n));

        if (tex_env_stage(TEX_STAGE_SHADOW))
        {
            glTexCoordPointer(3, T, s, (GLvoid *) offsetof (struct d_vert, p));

            if (tex_env_stage(TEX_STAGE_CLIP))
                glTexCoordPointer(3, T, s, (GLvoid *) offsetof (struct d_vert, p));

            tex_env_stage(TEX_STAGE_TEXTURE);
        }
        glTexCoordPointer(2, T, s, (GLvoid *) offsetof (struct d_vert, t));

        /* Draw the mesh. */

        glDrawElements(GL_TRIANGLES, mp->ebc, GL_UNSIGNED_SHORT, 0);
    }
}

static void sol_draw_mesh_debug(const struct d_mesh *mp,
                                struct s_rend *rend, int top)
{
#if !ENABLE_OPENGLES
    glDisable(GL_TEXTURE_2D);
    {
        const size_t s = sizeof (struct d_vert);
        const GLenum T = GL_FLOAT;

        if (!gli.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

        if (top) glColor4f_(0, 0.25f, 1.0f, 0.75f);
        else     glColor4f_(0, 0.5f, 1.0f, 0.75f);

        glBindBuffer_(GL_ARRAY_BUFFER, mp->vbo);
        glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, mp->ebo);

        glVertexPointer  (3, T, s, (GLvoid *) offsetof (struct d_vert, p));
        glNormalPointer  (   T, s, (GLvoid *) offsetof (struct d_vert, n));

        /* Draw the mesh. */

        glDrawElements(GL_TRIANGLES, mp->ebc, GL_UNSIGNED_SHORT, 0);

        glBindBuffer_(GL_ARRAY_BUFFER,         0);
        glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, 0);

        glColor4f_(1.0f, 1.0f, 1.0f, 1.0f);

        if (!gli.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    glEnable(GL_TEXTURE_2D);
#endif
}

/*---------------------------------------------------------------------------*/

static void sol_free_body(struct d_body *bp);

static int sol_load_body(struct d_body *bp,
                         const struct b_body *bq,
                         const struct s_draw *draw)
{
    sol_free_body(bp);
    int mi;

    bp->base = bq;
    bp->mc   =  0;

    /* Determine how many materials this body uses. */

    for (mi = 0; mi < draw->base->mc; ++mi)
        if (sol_count_body(bq, draw->base, mi))
            bp->mc++;

    /* Allocate and initialize a mesh for each material. */

    if (bp->mc > 0)
    {
        if ((bp->mv = (struct d_mesh *) calloc(bp->mc, sizeof (struct d_mesh))))
        {
            int mj = 0;

            for (mi = 0; mi < draw->base->mc; ++mi)
                if (sol_count_body(bq, draw->base, mi))
                    if (!sol_load_mesh(bp->mv + mj++, bq, draw, mi))
                    {
                        sol_free_body(bp);
                        return 0;
                    }
        }
        else
            bp->mc = 0;
    }

    /* Cache a mesh count for each pass. */

    for (mi = 0; mi < 5; ++mi)
        if (mi >= 0 && mi <= 4) bp->pass[mi] = sol_count_mesh(bp, mi);

    return 1;
}

static void sol_free_body(struct d_body *bp)
{
    int mi;

    if (!bp)
        return;

    if (bp->mv)
    {
        for (mi = 0; mi < bp->mc; ++mi)
            sol_free_mesh(bp->mv + mi);

        free(bp->mv);
        bp->mv = NULL;
    }

    bp->mc = 0;
}

static void sol_draw_body(const struct d_body *bp, struct s_rend *rend, int p)
{
    if (bp->mv) {
        for (int i = 0; i < bp->mc; ++i)
            sol_draw_mesh(bp->mv + i, rend, p);
    } else if (bp->mc) log_errorf("bp->mv returned NULL!\n");
}

static void sol_draw_body_debug(const struct d_body *bp, struct s_rend *rend, int top)
{
#if !ENABLE_OPENGLES
    if (bp->mv) {
        for (int i = 0; i < bp->mc; ++i)
            sol_draw_mesh_debug(bp->mv + i, rend, top);
    } else if (bp->mc) log_errorf("DEBUG: bp->mv returned NULL!\n");
#endif
}

/*---------------------------------------------------------------------------*/

int sol_load_draw(struct s_draw *draw, struct s_vary *vary, int s)
{
    int i;

    if (!draw || !vary || !vary->base)
        return 0;

    sol_free_draw(draw);
    memset(draw, 0, sizeof (struct s_draw));

    draw->vary = vary;
    draw->base = vary->base;

    /* Determine whether this file has reflective materials. */

    for (i = 0; i < draw->base->mc && !draw->reflective; i++)
        if (draw->base->mv && draw->base->mv[i].fl & M_REFLECTIVE)
        {
            draw->reflective = 1;
            break;
        }

    /* Cache all materials for this file. */

    mtrl_cache_sol(draw->base);

    /* Initialize shadow state. */

    draw->shadow_ui = -1;
    draw->shadowed  = s;

    /* Initialize all bodies for this file. */

    if (draw->base->bc)
    {
        if (!(draw->bv = (struct d_body *) (calloc(draw->base->bc, sizeof (*draw->bv)))))
        {
            sol_free_draw(draw);
            return 0;
        }

        draw->bc = draw->base->bc;

        for (i = 0; i < draw->bc; i++)
            if (!sol_load_body(draw->bv + i, draw->base->bv + i, draw))
            {
                sol_free_draw(draw);
                return 0;
            }
    }

    sol_load_bill(draw);

    return 1;
}

void sol_free_draw(struct s_draw *draw)
{
    if (!draw)
        return;

    if (draw->base)
        mtrl_free_sol(draw->base);

    sol_free_bill(draw);

    if (draw->bv) {
        for (int i = 0; i < draw->bc; i++)
            sol_free_body(draw->bv + i);

        free(draw->bv); draw->bv = NULL;
    }

    memset(draw, 0, sizeof (*draw));
}

/*---------------------------------------------------------------------------*/

static void sol_draw_all(const struct s_draw *draw, struct s_rend *rend, int p)
{
    /* Draw all meshes of all bodies matching the given material flags. */

    if (draw->bv) {
        for (int bi = 0; bi < draw->bc; ++bi)
            if (draw->bv[bi].pass[p]) {
                glPushMatrix();
                sol_transform(draw->vary, draw->vary->bv + bi, draw->shadow_ui);
                sol_draw_body(draw->bv + bi, rend, p);
                glPopMatrix();
            }
    } else if (draw->bc) log_errorf("draw->bv returned NULL!\n");
}

static void sol_draw_all_debug(const struct s_draw *draw, struct s_rend *rend)
{
#if !ENABLE_OPENGLES
    /* Draw all meshes of all bodies matching the given material flags. */

    if (draw->bv) {
        for (int bi = 0; bi < draw->bc; ++bi) {
            glPushMatrix();
            sol_transform(draw->vary, draw->vary->bv + bi, draw->shadow_ui);
            sol_draw_body_debug(draw->bv + bi, rend, bi == 0);
            glPopMatrix();
        }
    } else if (draw->bc) log_errorf("DEBUG: draw->bv returned NULL!\n");
#endif
}

/*---------------------------------------------------------------------------*/

void sol_draw(const struct s_draw *draw, struct s_rend *rend, int mask, int test)
{
    /* Disable shadowed material setup if not requested. */

    if (rend) rend->skip_flags |= (draw->shadowed ? 0 : M_SHADOWED);

    /* Render all opaque geometry, decals last. */

    sol_draw_all(draw, rend, PASS_OPAQUE);
    sol_draw_all(draw, rend, PASS_OPAQUE_DECAL);

    /* Render all transparent geometry, decals first. */

    if (!test) glDisable(GL_DEPTH_TEST);
    if (!mask) glDepthMask(GL_FALSE);
    {
        sol_draw_all(draw, rend, PASS_TRANSPARENT_DECAL);
        sol_draw_all(draw, rend, PASS_TRANSPARENT);
    }
    if (!mask) glDepthMask(GL_TRUE);
    if (!test) glEnable(GL_DEPTH_TEST);

    /* Revert the buffer object state. */

    glBindBuffer_(GL_ARRAY_BUFFER,         0);
    glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, 0);

    if (rend) rend->skip_flags = 0;
}

void sol_draw_debug(const struct s_draw *draw, struct s_rend *rend)
{
#if !ENABLE_OPENGLES
    if (config_cheat()) {
        if (rend) rend->skip_flags |= (draw->shadowed ? 0 : M_SHADOWED);

        glDisable(GL_DEPTH_TEST);
        sol_draw_all_debug(draw, rend);
        glEnable(GL_DEPTH_TEST);

        /* Revert the buffer object state. */

        glBindBuffer_(GL_ARRAY_BUFFER,         0);
        glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, 0);

        if (rend) rend->skip_flags = 0;
    }
#endif
}

void sol_refl(const struct s_draw *draw, struct s_rend *rend)
{
    /* Disable shadowed material setup if not requested. */

    if (rend) rend->skip_flags |= (draw->shadowed ? 0 : M_SHADOWED);

    /* Render all reflective geometry. */

    sol_draw_all(draw, rend, PASS_REFLECTIVE);

    /* Revert the buffer object state. */

    glBindBuffer_(GL_ARRAY_BUFFER,         0);
    glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, 0);

    if (rend) rend->skip_flags = 0;
}

void sol_back(const struct s_draw *draw,
              struct s_rend *rend,
              float n, float f, float t)
{
    if (!(draw && draw->base &&
          draw->base->rc && draw->base->rv)) return;

    glDepthMask(GL_FALSE);

    sol_bill_enable(draw);
    {
        int ri;

        /* Consider each billboard. */

        for (ri = 0; ri < draw->base->rc; ri++)
        {
            const struct b_bill *rp = draw->base->rv + ri;

            /* Skip particle billboards in background distance pass. */

            if (draw->base->mv[rp->mi].fl & M_PARTICLE)
                continue;

            /* Render only billboards at distances between n and f. */

            if (n <= rp->d && rp->d < f)
            {
                float T = (rp->t > 0.0f) ? (fmodf(t, rp->t) - rp->t / 2) : 0;

                float w = rp->w[0] + rp->w[1] * T + rp->w[2] * T * T;
                float h = rp->h[0] + rp->h[1] * T + rp->h[2] * T * T;

                /* Render only billboards facing the viewer. */

                if (w > 0 && h > 0)
                {
                    float rx = rp->rx[0] + rp->rx[1] * T + rp->rx[2] * T * T;
                    float ry = rp->ry[0] + rp->ry[1] * T + rp->ry[2] * T * T;
                    float rz = rp->rz[0] + rp->rz[1] * T + rp->rz[2] * T * T;

                    r_apply_mtrl(rend, draw->base->mtrls[rp->mi]);

                    glPushMatrix();
                    {
                        if (ry) glRotatef(ry, 0.0f, 1.0f, 0.0f);
                        if (rx) glRotatef(rx, 1.0f, 0.0f, 0.0f);

                        glTranslatef(0.0f, 0.0f, -rp->d);

                        if (rp->fl & B_FLAT)
                        {
                            glRotatef(-rx - 90.0f, 1.0f, 0.0f, 0.0f);
                            glRotatef(-ry,         0.0f, 0.0f, 1.0f);
                        }
                        if (rp->fl & B_EDGE)
                            glRotatef(-rx,         1.0f, 0.0f, 0.0f);

                        if (rz) glRotatef(rz, 0.0f, 0.0f, 1.0f);

                        glScalef(w, h, 1.0f);

                        sol_draw_bill(rp->fl & B_EDGE);
                    }
                    glPopMatrix();
                }
            }
        }
    }
    sol_bill_disable();

    glDepthMask(GL_TRUE);
}

/*
 * Render billboards with optional entity position scaling s. Position scaling
 * is applied separately from quad size so particle quads stay square under
 * non-uniform {r, h, r} transforms.
 */
void sol_bill(const struct s_draw *draw,
              struct s_rend *rend,
              const float *M,
              const float *s,
              float t)
{
    float p[3];
    int color_set = 0;

    if (!(draw && draw->base &&
          draw->base->rc && draw->base->rv)) return;

    sol_bill_enable(draw);
    {
        int ri;

        for (ri = 0; ri < draw->base->rc; ++ri)
        {
            const struct b_bill *rp = draw->base->rv + ri;

            int fl;
            float T, S, w, h, rx, ry, rz;
            float k = 1.0f;

            /* Calculate the position without modelview to preserve the billboard effect. */

<<<<<<< HEAD
            r_apply_mtrl(rend, draw->base->mtrls[rp->mi]);

            /* Apply optional entity position scale without shearing the quad. */

            if (s)
            {
                p[0] *= s[0];
                p[1] *= s[1];
                p[2] *= s[2];
            }

=======
            sol_entity_world(p, draw->vary, draw->vary->rv[ri].mi, draw->vary->rv[ri].mj, rp->p);

            /* Apply optional entity position scale without shearing the quad. */

            if (s)
            {
                p[0] *= s[0];
                p[1] *= s[1];
                p[2] *= s[2];
            }

            r_apply_mtrl(rend, draw->base->mtrls[rp->mi]);

>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
            fl = rend->curr_mtrl.base.fl;

            /*
             * Pulse brightness over time (2 rad/s); offset each billboard
             * by the golden angle (pi * (3 - sqrt(5)) ~= 2.3999632 rad)
             * so phases spread evenly across ri without pulsing in sync
             * or forming repeating patterns.
             */

            if (fl & M_SPARKLE)
            {
<<<<<<< HEAD
                k = fsinf(t * 2.0f + (float)ri * 2.3999632f);
=======
                k = fsinf(t * 2.0f + (float) ri * 2.3999632f);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee

                if (k <= 0.0f)
                    continue;
            }

            T = rp->t * t;
            S = fsinf(T);

<<<<<<< HEAD
            w  = rp->w[0] + rp->w[1] * T + rp->w[2] * S;
            h  = rp->h[0] + rp->h[1] * T + rp->h[2] * S;
=======
            w  = rp->w [0] + rp->w [1] * T + rp->w [2] * S;
            h  = rp->h [0] + rp->h [1] * T + rp->h [2] * S;
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
            rx = rp->rx[0] + rp->rx[1] * T + rp->rx[2] * S;
            ry = rp->ry[0] + rp->ry[1] * T + rp->ry[2] * S;
            rz = rp->rz[0] + rp->rz[1] * T + rp->rz[2] * S;

            /* Apply material diffuse and sparkle intensity via glColor. */

            if (fl & M_PARTICLE)
            {
                const float *d = rend->curr_mtrl.base.d;

<<<<<<< HEAD
                glColor4f_(d[0], d[1], d[2], d[3] * k);
=======
                glColor4f(d[0], d[1], d[2], d[3] * k);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
                color_set = 1;
            }
            else if (fl & M_SPARKLE)
            {
<<<<<<< HEAD
                glColor4f_(1.0f, 1.0f, 1.0f, k);
=======
                glColor4f(1.0f, 1.0f, 1.0f, k);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
                color_set = 1;
            }
            else if (color_set)
            {
<<<<<<< HEAD
                glColor4f_(1.0f, 1.0f, 1.0f, 1.0f);
=======
                glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
                color_set = 0;
            }

            glPushMatrix();
            {
                glTranslatef(p[0], p[1], p[2]);

                if (M && ((rp->fl & B_NOFACE) == 0)) glMultMatrixf(M);

                if (fabsf(rx) > 0.0f) glRotatef(rx, 1.0f, 0.0f, 0.0f);
                if (fabsf(ry) > 0.0f) glRotatef(ry, 0.0f, 1.0f, 0.0f);
                if (fabsf(rz) > 0.0f) glRotatef(rz, 0.0f, 0.0f, 1.0f);

                glScalef(w, h, 1.0f);

                sol_draw_bill(GL_FALSE);
            }
            glPopMatrix();
        }
    }
    sol_bill_disable();

    /* Restore default color if any billboard modified it. */

    if (color_set)
<<<<<<< HEAD
        glColor4f_(1.0f, 1.0f, 1.0f, 1.0f);
}

/*---------------------------------------------------------------------------*/

static float fade_color[3];

void sol_fade_color(float r, float g, float b)
{
    fade_color[0] = r;
    fade_color[1] = g;
    fade_color[2] = b;
=======
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
}

void sol_fade(const struct s_draw *draw, struct s_rend *rend, float k)
{
    if (k > 0.0f)
    {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        {
            unsigned char motionblur_cfv[4] = DRAW_COLOR4FV_CNF_MOTIONBLUR;

            glDisable(GL_DEPTH_TEST);
            glDisable(GL_TEXTURE_2D);

            sol_bill_enable(draw);
            r_apply_mtrl(rend, default_mtrl);
            glColor4f_(fade_color[0], fade_color[1], fade_color[2], k);
            glPushColor4_();
            glScalef(2.0f, 2.0f, 1.0f);
            sol_draw_bill(GL_FALSE);
            glPopColor4_();
            sol_bill_disable();

            glColor4f_(motionblur_cfv[0], motionblur_cfv[1], motionblur_cfv[2],
                       motionblur_cfv[3]);

            glEnable(GL_TEXTURE_2D);
            glEnable(GL_DEPTH_TEST);
        }
    }
}

/*---------------------------------------------------------------------------*/

int sol_load_full(struct s_full *full, const char *filename, int s)
{
    if (full && filename && *filename)
    {
        memset(full, 0, sizeof (*full));

        if (sol_load_base(&full->base, filename))
        {
            if (sol_load_vary(&full->vary, &full->base) &&
                sol_load_draw(&full->draw, &full->vary, s))
                return 1;

            sol_free_full(full);
        }
    }

    return 0;
}

void sol_free_full(struct s_full *full)
{
    if (!full)
        return;

    sol_free_draw(&full->draw);
    sol_free_vary(&full->vary);
    sol_free_base(&full->base);
    memset(full, 0, sizeof (*full));
}

/*---------------------------------------------------------------------------*/

#if _MSC_VER && _DEBUG
static void check_mtrl(const char *name, GLenum pname, GLuint curr)
{
    static char buff[64];

    GLuint  real;
    GLfloat v[4];

    glGetMaterialfv(GL_FRONT, pname, v);

    if (pname != GL_SHININESS)
        real = ((GLuint) tobyte(v[0])       |
                         tobyte(v[1]) << 8  |
                         tobyte(v[2]) << 16 |
                         tobyte(v[3]) << 24);
    else
        real = (tobyte(v[0]));

    if (real != curr)
    {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sprintf_s(buff, sizeof (buff),
#else
        sprintf(buff,
#endif
                "[!] PB+NB WGCL DEBUG MTRL ERROR: %s mismatch (0x%08X -> 0x%08X)\n", name, real, curr);

        OutputDebugStringA(buff);
    }
}

static void assert_mtrl_devenv(const struct mtrl* mp)
{
    if (glIsEnabled(GL_COLOR_MATERIAL))
        return;

    check_mtrl("ambient",   GL_AMBIENT,   mp->a);
    check_mtrl("diffuse",   GL_DIFFUSE,   mp->d);
    check_mtrl("specular",  GL_SPECULAR,  mp->s);
    check_mtrl("emission",  GL_EMISSION,  mp->e);
    check_mtrl("shininess", GL_SHININESS, mp->h);
}

#define assert_mtrl assert_mtrl_devenv
#elif defined(__EMSCRIPTEN__) && _DEBUG
static void check_mtrl(const char *name, GLenum pname, GLuint curr)
{
    static char buff[64];

    GLuint  real;
    GLfloat v[4];

    glGetMaterialfv(GL_FRONT, pname, v);

    if (pname != GL_SHININESS)
        real = ((GLuint) tobyte(v[0])       |
                         tobyte(v[1]) << 8  |
                         tobyte(v[2]) << 16 |
                         tobyte(v[3]) << 24);
    else
        real = (tobyte(v[0]));

    if (real != curr)
    {
        sprintf(buff,
                "MTRL ERROR: %s mismatch (0x%08X -> 0x%08X)\n", name, real, curr);

        log_errorf(buff);
    }
}

static void assert_mtrl_emsdk(const struct mtrl* mp)
{
    if (glIsEnabled(GL_COLOR_MATERIAL))
        return;

    check_mtrl("ambient",   GL_AMBIENT,   mp->a);
    check_mtrl("diffuse",   GL_DIFFUSE,   mp->d);
    check_mtrl("specular",  GL_SPECULAR,  mp->s);
    check_mtrl("emission",  GL_EMISSION,  mp->e);
    check_mtrl("shininess", GL_SHININESS, mp->h);
}

#define assert_mtrl assert_mtrl_emsdk
#elif DEBUG_MTRL
static void check_mtrl(const char *name, GLenum pname, GLuint curr)
{
    static char buff[64];

    GLuint  real;
    GLfloat v[4];

    glGetMaterialfv(GL_FRONT, pname, v);

    if (pname != GL_SHININESS)
        real = (tobyte(v[0])       |
                tobyte(v[1]) << 8  |
                tobyte(v[2]) << 16 |
                tobyte(v[3]) << 24);
    else
        real = (tobyte(v[0]));

    if (real != curr)
    {
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
        sprintf_s(buff, sizeof (buff),
#else
        sprintf(buff,
#endif
                "%s mismatch (0x%08X -> 0x%08X)", name, real, curr);

        if (gli.string_marker)
            glStringMarker_(buff);
    }
}

static void assert_mtrl(const struct mtrl *mp)
{
    if (glIsEnabled(GL_COLOR_MATERIAL))
        return;

    check_mtrl("ambient",   GL_AMBIENT,   mp->a);
    check_mtrl("diffuse",   GL_DIFFUSE,   mp->d);
    check_mtrl("specular",  GL_SPECULAR,  mp->s);
    check_mtrl("emission",  GL_EMISSION,  mp->e);
    check_mtrl("shininess", GL_SHININESS, mp->h);
}
#endif

void r_color_mtrl(struct s_rend *rend, int enable)
{
    int changed = rend->color_mtrl != enable;

    if (enable)
    {
        glEnable(GL_COLOR_MATERIAL);

        rend->color_mtrl = 1;
    }
    else
    {
        float motionblur_cfv[4] = DRAW_COLOR4FV_CNF_MOTIONBLUR;

        glColor4f_(motionblur_cfv[0], motionblur_cfv[1], motionblur_cfv[2],
                   motionblur_cfv[3]);

        glDisable(GL_COLOR_MATERIAL);

        rend->color_mtrl = 0;
    }

    if (changed && !enable) {
#if ENABLE_MOTIONBLUR!=0
        const float motionblur_d[4] = { 1.0f, 1.0f, 1.0f, config_motionblur() ? video_motionblur_alpha_get() : 1.0f };
        const float motionblur_a[4] = { 1.0f, 1.0f, 1.0f, config_motionblur() ? video_motionblur_alpha_get() : 1.0f };

        rend->curr_mtrl.d = touint(motionblur_d);
        rend->curr_mtrl.a = touint(motionblur_a);
#else
        rend->curr_mtrl.d = 0xffffffff;
        rend->curr_mtrl.a = 0xffffffff;
#endif
    }
}

void r_apply_mtrl(struct s_rend *rend, int mi)
{
    struct mtrl *mp = mtrl_get(mi);
    struct mtrl *mq = &rend->curr_mtrl;

    if (!mp || !mq)
        return;

    /* Mask ignored flags. */

    int mp_flags = mp->base.fl & ~rend->skip_flags;
    int mq_flags = mq->base.fl;

#if DEBUG_MTRL || (_MSC_VER && _DEBUG) || (defined(__EMSCRIPTEN__) && _DEBUG)
    //assert_mtrl(&rend->curr_mtrl);
#endif

    /* Bind the texture. */

    if (mp->o != mq->o) glBindTexture_(GL_TEXTURE_2D, mp->o);

    /* Set material properties. */

#if ENABLE_MOTIONBLUR!=0
    if (config_get_d(CONFIG_MOTIONBLUR) && video_perf() < 90)
    {
        float d_blur[4]; v_cpy(d_blur, mp->base.d); d_blur[3] = mp->base.d[3] * video_motionblur_alpha_get();
        float a_blur[4]; v_cpy(a_blur, mp->base.a); a_blur[3] = mp->base.a[3] * video_motionblur_alpha_get();
        float s_blur[4]; v_cpy(s_blur, mp->base.s); s_blur[3] = mp->base.s[3] * video_motionblur_alpha_get();
        float e_blur[4]; v_cpy(e_blur, mp->base.e); e_blur[3] = mp->base.e[3] * video_motionblur_alpha_get();

        /* HACK: Force set texture color filter from diffuse material color! */

        /*if (!config_get_d(CONFIG_REFLECTION) && (mp_flags & M_REFLECTIVE))
            glColor4f_(d_blur[0] * d_blur[3], d_blur[1] * d_blur[3], d_blur[2] * d_blur[3], 1.0f);
        else
            glColor4f_(d_blur[0], d_blur[1], d_blur[2], d_blur[3]);*/

        if (mp->d != mq->d)
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   d_blur);
        if (mp->a != mq->a)
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   a_blur);
        if (mp->s != mq->s)
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  s_blur);
        if (mp->e != mq->e)
            glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  e_blur);
        if (mp->h != mq->h)
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mp->base.h);
    }
    else
#endif
    {
        /* HACK: Force set texture color filter from diffuse material color! */

        /*if (!config_get_d(CONFIG_REFLECTION) && (mp_flags & M_REFLECTIVE))
            glColor4f_(mp->base.d[0] * mp->base.d[3], mp->base.d[1] * mp->base.d[3], mp->base.d[2] * mp->base.d[3], 1.0f);
        else
            glColor4f_(mp->base.d[0], mp->base.d[1], mp->base.d[2], mp->base.d[3]);*/

        if (mp->d != mq->d)
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   mp->base.d);
        if (mp->a != mq->a)
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   mp->base.a);
        if (mp->s != mq->s)
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  mp->base.s);
        if (mp->e != mq->e)
            glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  mp->base.e);
        if (mp->h != mq->h)
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mp->base.h);
    }

    /* Ball shadow. */

    if ((mp_flags & M_SHADOWED) ^ (mq_flags & M_SHADOWED))
    {
        if (mp_flags & M_SHADOWED)
            shad_draw_set();
        else shad_draw_clr();
    }

    /* Environment mapping. */

#if !ENABLE_OPENGLES
    if ((mp_flags & M_ENVIRONMENT) ^ (mq_flags & M_ENVIRONMENT))
    {
        if (mp_flags & M_ENVIRONMENT)
        {
            glEnable(GL_TEXTURE_GEN_S);
            glEnable(GL_TEXTURE_GEN_T);

            glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_SPHERE_MAP);
            glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_SPHERE_MAP);
        }
        else
        {
            glDisable(GL_TEXTURE_GEN_S);
            glDisable(GL_TEXTURE_GEN_T);
        }
    }
#endif

    /* Additive blending. */

    if ((mp_flags & M_ADDITIVE) ^ (mq_flags & M_ADDITIVE))
        glBlendFunc(GL_SRC_ALPHA, mp_flags & M_ADDITIVE ?
                                  GL_ONE : GL_ONE_MINUS_SRC_ALPHA);

    /* Visibility-from-behind. */

    if ((mp_flags & M_TWO_SIDED) ^ (mq_flags & M_TWO_SIDED))
    {
        if (mp_flags & M_TWO_SIDED)
            glDisable(GL_CULL_FACE);
        else glEnable(GL_CULL_FACE);

        glLightModelf(GL_LIGHT_MODEL_TWO_SIDE, mp_flags & M_TWO_SIDED ? 1 : 0);
    }

    /* Decal offset. */

    if ((mp_flags & M_DECAL) ^ (mq_flags & M_DECAL))
    {
        if (mp_flags & M_DECAL)
        {
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(-1.0f, -2.0f);
        }
        else glDisable(GL_POLYGON_OFFSET_FILL);
    }

    /* Alpha test. */

    if ((mp_flags & M_ALPHA_TEST) ^ (mq_flags & M_ALPHA_TEST))
    {
        if (mp_flags & M_ALPHA_TEST)
        {
            glAlphaFunc(mtrl_func(mp->base.alpha_func), mp->base.alpha_ref);
            glEnable(GL_ALPHA_TEST);
        }
        else glDisable(GL_ALPHA_TEST);
    }

    if (((mp_flags & mq_flags) & M_ALPHA_TEST) && (mp->base.alpha_func !=
                                                   mq->base.alpha_func ||
                                                   mp->base.alpha_ref !=
                                                   mq->base.alpha_ref))
    {
        /* Update alpha function. */

        glAlphaFunc(mtrl_func(mp->base.alpha_func), mp->base.alpha_ref);
    }

    /* Lighting. */

    if ((mp_flags & M_LIT) ^ (mq_flags & M_LIT))
    {
        if (mp_flags & M_LIT)
            glEnable(GL_LIGHTING);
        else glDisable(GL_LIGHTING);
    }

    /* Update current material state. */

    memcpy(mq, mp, sizeof (struct mtrl));

    mq->base.fl = mp_flags;
}

void r_draw_enable(struct s_rend *rend)
{
    memset(rend, 0, sizeof (*rend));

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    glBindTexture_(GL_TEXTURE_2D, 0);

    const struct mtrl *def = mtrl_get(default_mtrl);
    if (def)
        rend->curr_mtrl = *def;
}

void r_draw_disable(struct s_rend *rend)
{
    r_apply_mtrl(rend, default_mtrl);

    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

/*---------------------------------------------------------------------------*/
