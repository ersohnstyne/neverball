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

#include <string.h>
#include <math.h>
#include <stdarg.h>

#include "glext.h"
#include "geom.h"
#include "ball.h"
#include "part.h"
#include "vec3.h"
#include "image.h"
#include "config.h"
#include "video.h"
#include "log.h"

#include "solid_draw.h"
#include "solid_sim.h"

/* GL_CLAMP_TO_EDGE turns into the GL_CLAMP */
#ifdef GL_CLAMP_TO_EDGE
#undef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x2900
#endif

/*---------------------------------------------------------------------------*/

const struct tex_env *curr_tex_env;

static void tex_env_conf_default(int, int);
static void tex_env_conf_shadow (int, int);
static void tex_env_conf_pose   (int, int);

const struct tex_env tex_env_default = {
    tex_env_conf_default, 1,
    {{ GL_TEXTURE0, TEX_STAGE_TEXTURE }}
};

const struct tex_env tex_env_shadow = {
    tex_env_conf_shadow, 2,
    {{ GL_TEXTURE0, TEX_STAGE_SHADOW  },
     { GL_TEXTURE1, TEX_STAGE_TEXTURE }}
};

const struct tex_env tex_env_shadow_clip = {
    tex_env_conf_shadow, 3,
    {{ GL_TEXTURE0, TEX_STAGE_SHADOW  },
     { GL_TEXTURE1, TEX_STAGE_CLIP    },
     { GL_TEXTURE2, TEX_STAGE_TEXTURE }}
};

const struct tex_env tex_env_pose = {
    tex_env_conf_pose, 2,
    {{ GL_TEXTURE0, TEX_STAGE_SHADOW  },
     { GL_TEXTURE1, TEX_STAGE_TEXTURE }}
};

static void tex_env_conf_default(int stage, int enable)
{
    switch (stage)
    {
    case TEX_STAGE_TEXTURE:
        if (enable)
        {
            glEnable(GL_TEXTURE_2D);

            /* Modulate is the default mode. */

            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            glMatrixMode(GL_MODELVIEW);
        }
        else glDisable(GL_TEXTURE_2D);
        break;
    }
}

static void tex_env_conf_shadow(int stage, int enable)
{
    switch (stage)
    {
    case TEX_STAGE_SHADOW:
        if (enable)
        {
            glDisable(GL_TEXTURE_2D);

            /* Modulate primary color and shadow alpha. */

            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);

            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PREVIOUS);
            glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_TEXTURE);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_ONE_MINUS_SRC_ALPHA);

            /* Copy incoming alpha. */

            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_ALPHA, GL_PREVIOUS);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);

            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            glMatrixMode(GL_MODELVIEW);
        }
        else glDisable(GL_TEXTURE_2D);
        break;

    case TEX_STAGE_CLIP:
        if (enable)
        {
            glDisable(GL_TEXTURE_2D);

            /* Interpolate shadowed and non-shadowed primary color. */

            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);

            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_INTERPOLATE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, GL_PREVIOUS);
            glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_PRIMARY_COLOR);
            glTexEnvi(GL_TEXTURE_ENV, GL_SRC2_RGB, GL_TEXTURE);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB, GL_SRC_COLOR);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_RGB, GL_SRC_ALPHA);

            /* Copy incoming alpha. */

            glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
            glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_ALPHA, GL_PREVIOUS);
            glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);

            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            glMatrixMode(GL_MODELVIEW);
        }
        else glDisable(GL_TEXTURE_2D);
        break;

    case TEX_STAGE_TEXTURE:
        tex_env_conf_default(TEX_STAGE_TEXTURE, enable);
        break;
    }
}

static void tex_env_conf_pose(int stage, int enable)
{
    /*
     * We can't do the obvious thing and use a single texture unit for
     * this, because everything assumes that the "texture" stage is
     * permanently available.
     */

    switch (stage)
    {
    case TEX_STAGE_SHADOW:
        if (enable)
        {
            glDisable(GL_TEXTURE_2D);

            /* Make shadow texture override everything else. */

            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        }
        else glDisable(GL_TEXTURE_2D);
        break;

    case TEX_STAGE_TEXTURE:
        tex_env_conf_default(stage, enable);
        break;
    }
}

static void tex_env_conf(const struct tex_env *env, int enable)
{
    size_t i;

    for (i = 0; i < env->count; i++)
    {
        const struct tex_stage *st = &env->stages[i];
        glActiveTexture_(st->unit);
        glClientActiveTexture_(st->unit);
        env->conf(st->stage, enable);
    }

    /* Last stage remains selected. */
}

/*
 * Set up current texture pipeline.
 */
void tex_env_active(const struct tex_env *env)
{
    if (curr_tex_env == env)
        return;

    if (curr_tex_env)
    {
        tex_env_conf(curr_tex_env, 0);
        curr_tex_env = NULL;
    }

    tex_env_conf(env, 1);
    curr_tex_env = env;
}

/*
 * Select an appropriate texture pipeline out of several.
 */
void tex_env_select(const struct tex_env *first, ...)
{
    const struct tex_env *sel = &tex_env_default;
    const struct tex_env *env;

    va_list ap;

    va_start(ap, first);

    for (env = first; env; env = va_arg(ap, const struct tex_env *))
        if (env->count <= gli.max_texture_units && env->count >= sel->count)
            sel = env;

    va_end(ap);

    tex_env_active(sel);
}

/*
 * Select stage of the current texture pipeline.
 */
int tex_env_stage(int stage)
{
    size_t i;

    if (curr_tex_env)
    {
        for (i = 0; i < curr_tex_env->count; i++)
        {
            const struct tex_stage *st = &curr_tex_env->stages[i];

            if (st->stage == stage)
            {
                glActiveTexture_(st->unit);
                glClientActiveTexture_(st->unit);
                return 1;
            }
        }
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

enum
{
    GEOM_NONE = -1,

    GEOM_COIN,
    GEOM_COIN5,
    GEOM_COIN10,
    GEOM_COIN25,
    GEOM_COIN50,
    GEOM_COIN100,
    GEOM_GROW,
    GEOM_SHRINK,
    GEOM_CLOCK5,
    GEOM_CLOCK15,
    GEOM_CLOCK30,
#if NB_HAVE_PB_BOTH==1
    GEOM_PUSUPERSPEED,
    GEOM_PUPOWBLOCK,
#endif

    GEOM_MAX
};

enum beam_style
{
    BEAM_STYLE_NONE = -1,

    BEAM_STYLE_1_7_0,
    BEAM_STYLE_1_6_0,
    BEAM_STYLE_1_5_4,
    BEAM_STYLE_1_5_3,

    BEAM_MAX
};

static int beam_styles;

static const char item_sols[GEOM_MAX][PATHMAX] = {
    "item/coin/coin.sol",
    "item/coin/coin5.sol",
    "item/coin/coin10.sol",
    "item/coin/coin25.sol",
    "item/coin/coin50.sol",
    "item/coin/coin100.sol",
    "item/grow/grow.sol",
    "item/shrink/shrink.sol",
    "item/clock/clock5.sol",
    "item/clock/clock15.sol",
    "item/clock/clock30.sol",
#if NB_HAVE_PB_BOTH==1
    "item/pu/superspeed.sol",
    "item/pu/powblock.sol",
#endif
};

static struct s_full maxspeed;

static struct s_full beam;
static struct s_full jump;
static struct s_full goal;
static struct s_full flag;
static struct s_full mark;
static struct s_full vect;
static struct s_full back;
static struct s_full item[GEOM_MAX];
#ifdef MAPC_INCLUDES_CHKP
static struct s_full chkp;
#endif

static struct s_full chnk_pane;
static struct s_full chnk_ring[2];
static struct s_full chnk_ball;
static struct s_full chnk_jump;
static struct s_full chnk_goal;
static struct s_full chnk_swch;
#ifdef MAPC_INCLUDES_CHKP
static struct s_full chnk_chkp;
#endif

static int   back_state    = 0;

/*---------------------------------------------------------------------------*/

#define BEAM_INCLUDES_MULTISTYLE

void geom_init(void)
{
    int i;

    sol_load_full(&maxspeed, "geom/maxspeed/maxspeed.sol", 0);

    sol_load_full(&beam, "geom/beam/beam.sol", 0);

#if defined(BEAM_INCLUDES_MULTISTYLE)
    beam_styles = config_get_d(CONFIG_ACCOUNT_BEAM_STYLE);

    const char *style_name = "";
    char jump_style[MAXSTR];
    char goal_style[MAXSTR];

    switch (beam_styles)
    {
        case BEAM_STYLE_1_7_0:
            style_name = "rmst";
            break;
        case BEAM_STYLE_1_6_0:
            style_name = "v1";
            break;
        case BEAM_STYLE_1_5_4:
            style_name = "v2";
            break;
        case BEAM_STYLE_1_5_3:
            style_name = "v3";
            break;
    }

#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
    sprintf_s(jump_style, sizeof (jump_style), "geom/jump%s/jump%s.sol", style_name, style_name);
    sprintf_s(goal_style, sizeof (goal_style), "geom/goal%s/goal%s.sol", style_name, style_name);
#else
    sprintf(jump_style, "geom/jump%s/jump%s.sol", style_name, style_name);
    sprintf(goal_style, "geom/goal%s/goal%s.sol", style_name, style_name);
#endif

    if (!sol_load_full(&jump, jump_style, 0)) {
        sol_free_full(&jump);
        sol_load_full(&jump, "geom/jump/jump.sol", 0);
    }
    if (!sol_load_full(&goal, goal_style, 0)) {
        sol_free_full(&goal);
        sol_load_full(&goal, "geom/goal/goal.sol", 0);
    }
#else
    sol_load_full(&jump, "geom/jump/jump.sol", 0);
<<<<<<< HEAD
    sol_load_full(&goal, "geom/goal/goal.sol", 0)
#endif
=======
    sol_load_full(&goal, "geom/goal/goal.sol", 0);
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee

    /* Match legacy jump particle size (half of goal's 0.16). */

    for (i = 0; i < jump.base.rc; i++)
        if (jump.base.mv[jump.base.rv[i].mi].fl & M_PARTICLE)
        {
            jump.base.rv[i].w[0] = 0.08f;
            jump.base.rv[i].h[0] = 0.08f;
        }
<<<<<<< HEAD

=======
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
    sol_load_full(&flag, "geom/flag/flag.sol", 0);
    sol_load_full(&mark, "geom/mark/mark.sol", 0);
    sol_load_full(&vect, "geom/vect/vect.sol", 0);

    back_state = sol_load_full(&back, "geom/back/back.sol", 0);

    for (i = 0; i < GEOM_MAX; i++)
        sol_load_full(&item[i], item_sols[i], 0);

#ifdef MAPC_INCLUDES_CHKP
    sol_load_full(&chkp, "geom/chkp/chkp.sol", 0);
#endif

    sol_load_full(&chnk_pane, "geom/chnk/chnk_pane.sol", 0);
    sol_load_full(&chnk_ring[0], "geom/chnk/chnk_ring1.sol", 0);
    sol_load_full(&chnk_ring[1], "geom/chnk/chnk_ring2.sol", 0);
    sol_load_full(&chnk_ball, "geom/chnk/chnk_ball.sol", 0);
    sol_load_full(&chnk_jump, "geom/chnk/chnk_jump.sol", 0);
    sol_load_full(&chnk_goal, "geom/chnk/chnk_goal.sol", 0);
    sol_load_full(&chnk_swch, "geom/chnk/chnk_swch.sol", 0);
#ifdef MAPC_INCLUDES_CHKP
    sol_load_full(&chnk_chkp, "geom/chnk/chnk_chkp.sol", 0);
#endif
}

void geom_free(void)
{
    int i;

    if (back_state)
    {
        sol_free_full(&back);
        back_state = 0;
    }

#ifdef MAPC_INCLUDES_CHKP
    sol_free_full(&chnk_chkp);
#endif
    sol_free_full(&chnk_swch);
    sol_free_full(&chnk_goal);
    sol_free_full(&chnk_jump);
    sol_free_full(&chnk_ball);
    sol_free_full(&chnk_ring[1]);
    sol_free_full(&chnk_ring[0]);
    sol_free_full(&chnk_pane);

#ifdef MAPC_INCLUDES_CHKP
    sol_free_full(&chkp);
#endif
    for (i = 0; i < GEOM_MAX; i++)
        sol_free_full(&item[i]);

    sol_free_full(&vect);
    sol_free_full(&mark);
    sol_free_full(&flag);
    sol_free_full(&goal);
    sol_free_full(&jump);
    sol_free_full(&beam);

    sol_free_full(&maxspeed);
}

void geom_step(float dt)
{
    int i;

    sol_move(&goal.vary, NULL, dt);
    sol_move(&jump.vary, NULL, dt);

    for (i = 0; i < GEOM_MAX; i++)
        sol_move(&item[i].vary, NULL, dt);

#if NB_HAVE_PB_BOTH==1 && defined(MAPC_INCLUDES_CHKP)
    sol_move(&chkp.vary, NULL, dt);
#endif

    sol_move(&chnk_ring[0].vary, NULL, dt);
    sol_move(&chnk_ring[1].vary, NULL, dt);

#if NB_HAVE_PB_BOTH==1 && defined(CONFIG_INCLUDES_MULTIBALLS)
    ball_multi_step(dt);
#else
    ball_step(dt);
#endif
}

/*---------------------------------------------------------------------------*/

static struct s_draw *item_file(const struct v_item *hp)
{
    int g = GEOM_COIN;

    if (hp)
    {
        switch (hp->t)
        {
            case ITEM_GROW:   g = GEOM_GROW;   break;
            case ITEM_SHRINK: g = GEOM_SHRINK; break;

            case ITEM_CLOCK:
                if      (hp->n >= 30) g = GEOM_CLOCK30;
                else if (hp->n >= 15) g = GEOM_CLOCK15;
                else                  g = GEOM_CLOCK5;
                break;

#if NB_HAVE_PB_BOTH==1
            case ITEM_2_2_0_SUPERSPEED: g = GEOM_PUSUPERSPEED; break;
            case ITEM_2_2_0_POWBLOCK:   g = GEOM_PUPOWBLOCK;   break;
#endif

            default:
                if      (hp->n >= 100) g = GEOM_COIN100;
                else if (hp->n >= 50)  g = GEOM_COIN50;
                else if (hp->n >= 25)  g = GEOM_COIN25;
                else if (hp->n >= 10)  g = GEOM_COIN10;
                else if (hp->n >= 5)   g = GEOM_COIN5;
                else                   g = GEOM_COIN;
                break;
        }
    }

    return &item[g].draw;
}

void item_color(const struct v_item *hp, float *c)
{
    const struct s_draw *draw = item_file(hp);

    c[0] = 1.0f;
    c[1] = 1.0f;
    c[2] = 1.0f;
    c[3] = 1.0f;

    if (draw && draw->base && draw->base->mtrls)
    {
        struct mtrl *mp = mtrl_get(draw->base->mtrls[0]);

        if (mp)
        {
            c[0] = mp->base.d[0];
            c[1] = mp->base.d[1];
            c[2] = mp->base.d[2];
            c[3] = mp->base.d[3];
        }
    }
}

void item_draw(struct s_rend *rend,
               const struct v_item *hp,
               const GLfloat *M, float t)
{
    const GLfloat s = ITEM_RADIUS;

    struct s_draw *draw = item_file(hp);

    glPushMatrix();
    {
        glScalef(s, s, s);

        glDepthMask(GL_FALSE);
<<<<<<< HEAD
        sol_bill(draw, rend, M, NULL, t);
=======
        {
            sol_bill(draw, rend, M, NULL, t);
        }
>>>>>>> 536cdb20174099701dc0431b4c179148712343ee
        glDepthMask(GL_TRUE);

        sol_draw(draw, rend, 0, 1);
    }
    glPopMatrix();
}

/*---------------------------------------------------------------------------*/

#define BACK_STACK_MAX 8

static struct back_grad_stack
{
    GLuint tex;
    char name[MAXSTR];
} back_stack[BACK_STACK_MAX];

static int back_depth = 0;

static char *grad_filename = NULL;

static int back_load_texture(const char *name)
{
    GLuint tex = make_image_from_file(name, IF_MIPMAP);

    if (tex)
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);

        if (grad_filename)
        {
            free(grad_filename);
            grad_filename = NULL;
        }

        grad_filename = strdup(name);
    }
    else log_errorf("Failed to load background image: \"%s\" / %s\n",
                    name, fs_error());

    return tex;
}

void back_push(const char *name)
{
    if (name && *name && back_depth < BACK_STACK_MAX)
    {
        GLuint tex = back_load_texture(name);

        if (tex)
        {
            SAFECPY(back_stack[back_depth].name, name);
            back_stack[back_depth].tex = tex;
            back_depth++;
        }
    }
    else if (name && *name)
    {
        for (int i = 0; i < BACK_STACK_MAX; i++)
        {
            if (i == 0)
            {
                /* Delete first index, if overflow */

                if (back_stack[i].tex)
                {
                    glDeleteTextures(1, &back_stack[i].tex);
                    back_stack[i].tex = 0;
                    memset(back_stack[i].name, 0, sizeof (back_stack[i].name));
                }
            }
            else
            {
                /* Move it back to the previous one, before creating new one */

                if (back_stack[i].tex)
                {
                    int tmp = back_stack[i].tex;

                    back_stack[i - 1].tex = tmp;
                    back_stack[i]    .tex = 0;
                    SAFECPY(back_stack[i - 1].name, back_stack[i].name);
                    memset(back_stack[i].name, 0, sizeof (back_stack[i].name));
                }
            }
        }

        GLuint tex = back_load_texture(name);

        if (tex)
        {
            SAFECPY(back_stack[back_depth - 1].name, name);
            back_stack[back_depth - 1].tex = tex;
        }
    }
}

void back_pop(void)
{
    if (back_depth > 0)
    {
        back_depth--;

        if (back_stack[back_depth].tex)
        {
            glDeleteTextures(1, &back_stack[back_depth].tex);
            back_stack[back_depth].tex = 0;
            memset(back_stack[back_depth].name, 0, sizeof (back_stack[back_depth].name));
        }
    }
}

void back_init(const char *name)
{
    back_push(name);
}

void back_free(void)
{
    back_pop();
}

int back_compare_filename(const char *s)
{
    if (!grad_filename || !s) return 0;

#ifndef NDEBUG
    const int r = strcmp(grad_filename, s) == 0;

    if (!r) log_errorf("Mismatch background gradient filename!: Current: %s; Expected: %s\n", grad_filename, s);
    return r;
#else
    return grad_filename ? strcmp(grad_filename, s) == 0 : 0;
#endif
}

void back_free_objects(void)
{
    for (int i = 0; i < back_depth; i++)
    {
        if (back_stack[back_depth].tex)
        {
            glDeleteTextures(1, &back_stack[back_depth].tex);
            back_stack[back_depth].tex = 0;
        }
    }

    if (back_state)
        sol_free_draw(&back.draw);

    if (grad_filename)
    {
        free(grad_filename);
        grad_filename = NULL;
    }
}

void back_load_objects(void)
{
    if (back_state)
        sol_load_draw(&back.draw, &back.vary, 0);

    for (int i = 0; i < back_depth; i++)
        back_stack[i].tex = back_load_texture(back_stack[i].name);
}

/*---------------------------------------------------------------------------*/

/* Draw max speed indicator with position (p) and angle (a) */

void maxspeed_draw(struct s_rend *rend)
{
    sol_draw(&maxspeed.draw, rend, 0, 1);
}

/*---------------------------------------------------------------------------*/

/* Draw a column of light with position p, color c, radius r, and height h. */

void beam_draw(struct s_rend *rend, const GLfloat *p,
                                    const GLfloat *c, GLfloat r, GLfloat h)
{
    const float clamped_radius = MAX(r, 0.01f);

    glPushMatrix();
    {
        unsigned char motionblur_cubv[4] = DRAW_COLOR4UBV_CNF_MOTIONBLUR;
        float motionblur_cfv[4] = DRAW_COLOR4FV_CNF_MOTIONBLUR;

        glTranslatef(p[0], p[1], p[2]);
        glScalef(clamped_radius, h, clamped_radius);
        glColor4f_((c[0] * motionblur_cfv[0]),
                   (c[1] * motionblur_cfv[1]),
                   (c[2] * motionblur_cfv[2]),
                   (c[3] * motionblur_cfv[3]));
        sol_draw(&beam.draw, rend, 1, 1);
    }
    glPopMatrix();
}

/* Scale meshes by (r, h, r); keep goal particle quads square at 0.16. */

void goal_draw(struct s_rend *rend, const GLfloat *p, GLfloat r, GLfloat h,
               const GLfloat *M, GLfloat t)
{
    if (r > 0.0f && h > 0.0f)
    {
        const GLfloat s[3] = { r, h, r };

        glPushMatrix();
        {
            glTranslatef(p[0], p[1], p[2]);

            glPushMatrix();
            {
                glScalef(r, h, r);
                sol_draw(&goal.draw, rend, 1, 1);
            }
            glPopMatrix();

            sol_bill(&goal.draw, rend, M, s, t);
        }
        glPopMatrix();
    }
}

/* Scale meshes by (r, h, r); keep jump particle quads square at 0.08. */

void jump_draw(struct s_rend *rend, const GLfloat *p, GLfloat r, GLfloat h,
               const GLfloat *M, GLfloat t)
{
    if (r > 0.0f && h > 0.0f)
    {
        const GLfloat s[3] = { r, h, r };

        glPushMatrix();
        {
            glTranslatef(p[0], p[1], p[2]);

            glPushMatrix();
            {
                glScalef(r, h, r);
                sol_draw(&jump.draw, rend, 1, 1);
            }
            glPopMatrix();

            sol_bill(&jump.draw, rend, M, s, t);
        }
        glPopMatrix();
    }
}

#ifdef MAPC_INCLUDES_CHKP
/* Scale meshes by (r, h, r); keep jump particle quads square at 0.08. */
void chkp_draw(struct s_rend *rend, const GLfloat *p, GLfloat r, GLfloat h,
               const GLfloat *M, GLfloat t)
{
    if (r > 0.0f && h > 0.0f)
    {
        const GLfloat s[3] = { r, h, r };

        glPushMatrix();
        {
            glTranslatef(p[0], p[1], p[2]);

            glPushMatrix();
            {
                glScalef(r, h, r);
                sol_draw(&chkp.draw, rend, 1, 1);
            }
            glPopMatrix();

            sol_bill(&chkp.draw, rend, M, s, t);
        }
        glPopMatrix();
    }
}
#endif

void flag_draw(struct s_rend *rend, const GLfloat *p)
{
    glPushMatrix();
    {
        unsigned char motionblur_c[4] = DRAW_COLOR4UBV_CNF_MOTIONBLUR;

        glTranslatef(p[0], p[1], p[2]);
        glColor4f_((motionblur_c[0] / 255.0f),
                   (motionblur_c[1] / 255.0f),
                   (motionblur_c[2] / 255.0f),
                   (motionblur_c[3] / 255.0f));
        sol_draw(&flag.draw, rend, 1, 1);
    }
    glPopMatrix();
}

void mark_draw(struct s_rend *rend)
{
    sol_draw(&mark.draw, rend, 1, 1);
}

void vect_draw(struct s_rend *rend)
{
    sol_draw(&vect.draw, rend, 0, 1);
    sol_draw(&vect.draw, rend, 0, 0);
}

void back_draw(struct s_rend *rend)
{
    struct mtrl *mp = mtrl_get(back.base.mtrls ? back.base.mtrls[0] : -1);

    if (mp)
        mp->o = back_stack[back_depth - 1].tex;

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    glPushMatrix();
    {
        glScalef(-BACK_DIST, BACK_DIST, -BACK_DIST);
        sol_draw(&back.draw, rend, 1, 1);
    }
    glPopMatrix();

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

void back_draw_easy(void)
{
    struct s_rend rend;

    r_draw_enable(&rend);
    back_draw(&rend);
    r_draw_disable(&rend);
}

/*---------------------------------------------------------------------------*/

/*
 * Map chunk overview support
 */

static int chnk_allow_mask  = 0;
static int chnk_allow_depth = 1;

void chnk_pane_draw(struct s_rend *rend)
{
    sol_draw(&chnk_pane.draw, rend, chnk_allow_mask, chnk_allow_depth);
}

void chnk_ring_draw(struct s_rend *rend, int dot_line)
{
    sol_draw(&chnk_ring[dot_line ? 1 : 0].draw,
             rend, chnk_allow_mask, chnk_allow_depth);
}

void chnk_ball_draw(struct s_rend *rend)
{
    sol_draw(&chnk_ball.draw, rend, chnk_allow_mask, chnk_allow_depth);
}

void chnk_jump_draw(struct s_rend *rend)
{
    sol_draw(&chnk_jump.draw, rend, chnk_allow_mask, chnk_allow_depth);
}

void chnk_goal_draw(struct s_rend *rend)
{
    sol_draw(&chnk_goal.draw, rend, chnk_allow_mask, chnk_allow_depth);
}

void chnk_swch_draw(struct s_rend *rend)
{
    sol_draw(&chnk_swch.draw, rend, chnk_allow_mask, chnk_allow_depth);
}

#ifdef MAPC_INCLUDES_CHKP
void chnk_chkp_draw(struct s_rend *rend)
{
    sol_draw(&chnk_chkp.draw, rend, chnk_allow_mask, chnk_allow_depth);
}
#endif

/*---------------------------------------------------------------------------*/

/*
 * A note about lighting and shadow: technically speaking, it's wrong.
 * The  light  position  and   shadow  projection  behave  as  if  the
 * light-source rotates with the  floor.  However, the skybox does not
 * rotate, thus the light should also remain stationary.
 *
 * The  correct behavior  would eliminate  a significant  3D  cue: the
 * shadow of  the ball indicates  the ball's position relative  to the
 * floor even  when the ball is  in the air.  This  was the motivating
 * idea  behind the  shadow  in  the first  place,  so correct  shadow
 * projection would only magnify the problem.
 */

static GLuint shad_text;
static GLuint clip_text;

static GLubyte clip_data[] = { 0xff, 0xff, 0x0, 0x0 };

void shad_init(void)
{
#if defined(SUPER_SHADOWS)
#else
    shad_text = make_image_from_file(IMG_SHAD, IF_MIPMAP);

    if (config_get_d(CONFIG_SHADOW) == 2)
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    /* Create the clip texture. */

    glGenTextures(1, &clip_text);
    glBindTexture_(GL_TEXTURE_2D, clip_text);

    glTexImage2D(GL_TEXTURE_2D, 0,
                 GL_LUMINANCE_ALPHA, 1, 2, 0,
                 GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, clip_data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#endif
}

void shad_free(void)
{
#if defined(SUPER_SHADOWS)
#else
    glDeleteTextures(1, &shad_text);
    glDeleteTextures(1, &clip_text);
#endif
}

void shad_draw_set(void)
{
#if defined(SUPER_SHADOWS)
#else
    if (tex_env_stage(TEX_STAGE_SHADOW))
    {
        glEnable(GL_TEXTURE_2D);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);

        glBindTexture_(GL_TEXTURE_2D, shad_text);

        if (tex_env_stage(TEX_STAGE_CLIP))
        {
            glEnable(GL_TEXTURE_2D);
            glEnableClientState(GL_TEXTURE_COORD_ARRAY);

            glBindTexture_(GL_TEXTURE_2D, clip_text);
        }

        tex_env_stage(TEX_STAGE_TEXTURE);
    }
#endif
}

void shad_draw_clr(void)
{
#if defined(SUPER_SHADOWS)
#else
    if (tex_env_stage(TEX_STAGE_SHADOW))
    {
        glBindTexture_(GL_TEXTURE_2D, 0);

        glDisable(GL_TEXTURE_2D);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);

        if (tex_env_stage(TEX_STAGE_CLIP))
        {
            glBindTexture_(GL_TEXTURE_2D, 0);

            glDisable(GL_TEXTURE_2D);
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        }

        tex_env_stage(TEX_STAGE_TEXTURE);
    }
#endif
}

/*---------------------------------------------------------------------------*/

/*
 * Configurable lights.
 */

#define LIGHT_MAX 3

struct light
{
    int enabled;

    GLfloat p[4];
    GLfloat d[4];
    GLfloat a[4];
    GLfloat s[4];
};

static const GLfloat default_ambient[4] = { 0.2f, 0.2f, 0.2f, 1.0f };

static const struct light default_ball_lights[LIGHT_MAX] = {
    {
        1,
        { -8.0f, +32.0f, -8.0f, 0.0f },

        { 1.0f, 0.8f, 0.8f, 1.0f },
        { 0.7f, 0.7f, 0.7f, 1.0f },
        { 1.0f, 0.8f, 0.8f, 1.0f }
    },
    {
        1,
        { +8.0f, +32.0f, +8.0f, 0.0f },

        { 0.8f, 1.0f, 0.8f, 1.0f },
        { 0.7f, 0.7f, 0.7f, 1.0f },
        { 0.8f, 1.0f, 0.8f, 1.0f },
    },
    {
        0,
        { 0.0f, 0.0f, 1.0f, 0.0f },

        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f },
    }
};

static const struct light default_putt_lights[LIGHT_MAX] = {
    {
        1,
        { +8.0f, +32.0f, +8.0f, 0.0f },

        { 1.0f, 1.0f, 1.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 1.0f, 1.0f, 1.0f, 1.0f }
    },
    {
        0,
        { 0.0f, 0.0f, 1.0f, 0.0f },

        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f }
    },
    {
        0,
        { 0.0f, 0.0f, 1.0f, 0.0f },

        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f }
    }
};

static int          light_mode = -1;
static GLfloat      light_ambient[4];
static struct light lights[LIGHT_MAX];

void light_reset(void)
{
    int mode = config_get_d(CONFIG_GAME);

    if (mode == GAME_PUTT || config_putt())
        memcpy(lights, default_putt_lights, sizeof (lights));
    else
        memcpy(lights, default_ball_lights, sizeof (lights));

    memcpy(light_ambient, default_ambient, sizeof (light_ambient));
    light_mode = mode;
}

void light_conf(void)
{
    if (light_mode != config_get_d(CONFIG_GAME))
        light_reset();

    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, light_ambient);

    for (int i = 0; i < ARRAYSIZE(lights); i++)
    {
        GLenum light = GL_LIGHT0 + i;

        if (lights[i].p[0] < -1.0f || lights[i].p[0] > 1.0f ||
            lights[i].p[1] < -1.0f || lights[i].p[1] > 1.0f ||
            lights[i].p[2] < -1.0f || lights[i].p[2] > 1.0f)
            v_nrm(lights[i].p, lights[i].p);

        glLightfv(light, GL_POSITION, lights[i].p);
        glLightfv(light, GL_DIFFUSE,  lights[i].d);
        glLightfv(light, GL_AMBIENT,  lights[i].a);
        glLightfv(light, GL_SPECULAR, lights[i].s);

        if (lights[i].enabled)
            glEnable(light);
        else
            glDisable(light);
    }
}

void light_load(void)
{
    static char buf[MAXSTR];

    int light = -1;

    fs_file fp;
    float   v[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    int     i;

    light_reset();

    if ((fp = fs_open_read("lights.txt")))
    {
        while (fs_gets(buf, sizeof (buf), fp))
        {
            strip_newline(buf);
#if _WIN32 && !defined(__EMSCRIPTEN__) && !_CRT_SECURE_NO_WARNINGS
            if (sscanf_s(buf, "light %d", &i) == 1)
            {
                if (i >= 0 && i < LIGHT_MAX)
                    light = i;
            }
            else if (sscanf_s(buf, "position %f %f %f %f",
                &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].p, v);
            }
            else if (sscanf_s(buf, "diffuse %f %f %f %f",
                &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].d, v);
            }
            else if (sscanf_s(buf, "ambient %f %f %f %f",
                &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].a, v);
                else
                    q_cpy(light_ambient, v);
            }
            else if (sscanf_s(buf, "specular %f %f %f %f",
                &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].s, v);
            }
#else
            if      (sscanf(buf, "light %d", &i) == 1)
            {
                if (i >= 0 && i < LIGHT_MAX)
                    light = i;
            }
            else if (sscanf(buf, "position %f %f %f %f",
                            &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].p, v);
            }
            else if (sscanf(buf, "diffuse %f %f %f %f",
                            &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].d, v);
            }
            else if (sscanf(buf, "ambient %f %f %f %f",
                            &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].a, v);
                else
                    q_cpy(light_ambient, v);
            }
            else if (sscanf(buf, "specular %f %f %f %f",
                            &v[0], &v[1], &v[2], &v[3]) == 4)
            {
                if (light >= 0)
                    q_cpy(lights[light].s, v);
            }
#endif
        }
        fs_close(fp);
    }
}

/*---------------------------------------------------------------------------*/

void circle_draw(float cx, float cy, float r, int fill, const GLubyte col[4])
{
    static float table[32][2];
    static int init = 0;
    GLfloat verts[34 * 2];
    int i;

    if (!init)
    {
        for (i = 0; i < 32; i++)
        {
            float a = (float) (2.0f * V_PI * i / 32.0f);
            table[i][0] = cosf(a);
            table[i][1] = sinf(a);
        }
        init = 1;
    }

    glBindBuffer_(GL_ARRAY_BUFFER, 0);
    glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, 0);

    if (fill)
    {
        verts[0] = cx;
        verts[1] = cy;
        for (i = 0; i < 32; i++)
        {
            verts[(i + 1) * 2 + 0] = cx + table[i][0] * r;
            verts[(i + 1) * 2 + 1] = cy + table[i][1] * r;
        }
        verts[33 * 2 + 0] = verts[2];
        verts[33 * 2 + 1] = verts[3];

        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(2, GL_FLOAT, 0, verts);
        glColor4ub(col[0], col[1], col[2], col[3]);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 34);
        glDisableClientState(GL_VERTEX_ARRAY);
    }
    else
    {
        for (i = 0; i < 32; i++)
        {
            verts[i * 2 + 0] = cx + table[i][0] * r;
            verts[i * 2 + 1] = cy + table[i][1] * r;
        }
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(2, GL_FLOAT, 0, verts);
        glColor4ub(col[0], col[1], col[2], col[3]);
        glDrawArrays(GL_LINE_LOOP, 0, 32);
        glDisableClientState(GL_VERTEX_ARRAY);
    }
}

void joystick_draw(float ox, float oy, float kx, float ky, float rb, float rk)
{
    static const GLubyte bound_fill[4] = { 0, 0, 0, 60 };
    static const GLubyte bound_ring[4] = { 255, 255, 255, 120 };
    static const GLubyte center_dot[4] = { 255, 255, 255, 180 };
    static const GLubyte knob_fill[4]  = { 255, 255, 255, 160 };
    static const GLubyte knob_ring[4]  = { 255, 255, 255, 240 };

    GLfloat line_verts[4] = {
        ox, oy,
        kx, ky
    };

    video_push_ortho();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer_(GL_ARRAY_BUFFER, 0);
    glBindBuffer_(GL_ELEMENT_ARRAY_BUFFER, 0);

    /* 1. Deflection vector line */
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 0, line_verts);
    glColor4ub(255, 255, 255, 140);
    glDrawArrays(GL_LINES, 0, 2);
    glDisableClientState(GL_VERTEX_ARRAY);

    /* 2. Outer bound circle */
    circle_draw(ox, oy, rb, 1, bound_fill);
    circle_draw(ox, oy, rb, 0, bound_ring);

    /* 3. Center anchor dot */
    circle_draw(ox, oy, rk * 0.25f, 1, center_dot);

    /* 4. Movable knob circle */
    circle_draw(kx, ky, rk, 1, knob_fill);
    circle_draw(kx, ky, rk, 0, knob_ring);

    glColor4ub(255, 255, 255, 255);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    video_pop_matrix();
}

/*---------------------------------------------------------------------------*/
