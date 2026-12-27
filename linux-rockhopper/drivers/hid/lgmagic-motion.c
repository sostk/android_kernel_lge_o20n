/*
 * Pointer maths for LG's Magic Remote: turns the gyroscope and accelerometer of the remote into
 * movements of a mouse pointer.
 *
 * The idea and the layout of the calibration come from lg-magic by Ilya Chelyadin and contributors
 * (https://github.com/brainrom/lg-magic, GPL v2). Different here: parts of a pixel are kept, so slow
 * movements work; the strength of 1 g is learned, because its place in the calibration is not the
 * same in every remote; the shake that shows the pointer is counted the way webOS does it.
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 */
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/math64.h>
#include <linux/string.h>
#include "lgmagic-motion.h"

#define STILL_SPEED	983		/* 0.015 rad/s, less is a hand that holds still */
#define BIAS_SPEED	3277		/* 0.05 rad/s, a gyro can be off by this much */
#define TREMBLE		(5 * Q16)	/* counts, a hand trembles more */
#define STILL_REPORTS	8
#define LEARN_REPORTS	40
#define SWING_REPORTS	80		/* 0.8 s, the same time webOS gives */

static s64 mul(s64 a, s64 b)
{
	return div_s64(a * b, 65536);
}

static u64 root(u64 x)
{
	u64 r = 0, bit = 1ULL << 62;

	while (bit > x)
		bit >>= 2;
	for (; bit; bit >>= 2) {
		if (x >= r + bit) {
			x -= r + bit;
			r = (r >> 1) + bit;
		} else
			r >>= 1;
	}
	return r;
}

static u64 length(const s64 v[3])
{
	return root((u64)(v[0] * v[0]) + (u64)(v[1] * v[1]) + (u64)(v[2] * v[2]));
}

static bool unit(s64 v[3])
{
	s64 n = length(v);
	int i;

	if (n < 16)
		return false;
	for (i = 0; i < 3; i++)
		v[i] = div64_s64(v[i] * Q16, n);
	return true;
}

static s64 dot(const s64 a[3], const s64 b[3])
{
	return mul(a[0], b[0]) + mul(a[1], b[1]) + mul(a[2], b[2]);
}

static void cross(const s64 a[3], const s64 b[3], s64 out[3])
{
	out[0] = mul(a[1], b[2]) - mul(a[2], b[1]);
	out[1] = mul(a[2], b[0]) - mul(a[0], b[2]);
	out[2] = mul(a[0], b[1]) - mul(a[1], b[0]);
}

/* Turn a vector. The gyro table has small numbers, so it is kept with 16 bits more (see table()) */
static void turn(const s64 m[3][3], const s64 v[3], int more, s64 out[3])
{
	int i;

	for (i = 0; i < 3; i++)
		out[i] = (m[i][0] * v[0] + m[i][1] * v[1] + m[i][2] * v[2]) >> (16 + more);
}

/* A 32 bit float as a whole number with "bits" bits after the point, no floating point in the kernel */
static int number(const u8 *p, int bits, s64 *out)
{
	u32 f = p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24;
	int e = (f >> 23) & 0xff, shift = e - 150 + bits;
	s64 v = (f & 0x7fffff) | 0x800000;

	if (e == 0xff || shift > 24)
		return -EINVAL;
	if (e == 0 || shift < -40)
		v = 0;
	else
		v = shift >= 0 ? v << shift : (v + (1LL << (-shift - 1))) >> -shift;
	*out = f >> 31 ? -v : v;
	return 0;
}

/* Read a 3x3 table. It has to be a turn (rows at right angles, not mirrored) times a size */
static int table(const u8 *p, int bits, s64 m[3][3], s64 turned[3][3], s64 min, s64 max)
{
	s64 c[3], n;
	int i, j;

	for (i = 0; i < 9; i++)
		if (number(p + 4 * i, bits, &m[i / 3][i % 3]) || abs(m[i / 3][i % 3]) > (1LL << 30))
			return -EINVAL;
	for (i = 0; i < 3; i++) {
		n = length(m[i]);
		if (n < min || n > max)
			return -EINVAL;
		for (j = 0; j < 3; j++)
			turned[i][j] = div64_s64(m[i][j] * Q16, n);
	}
	cross(turned[0], turned[1], c);
	if (dot(c, turned[2]) < Q16 * 15 / 16 || abs(dot(turned[0], turned[1])) > Q16 / 16)
		return -EINVAL;
	return 0;
}

#define GYRO_MORE 12		/* bits more for the gyro table */

static void use_gyro(struct lgmagic_motion *m)
{
	int i;

	/* it points along the second axis of the sensor */
	for (i = 0; i < 3; i++)
		m->point[i] = m->gyro[i][1];
	unit(m->point);
	m->up_ok = m->right_ok = false;
	m->one_g = 0;
}

/* What an MR20 and an MR25 have in their calibration. Used until the remote sends its own */
void lgmagic_motion_init(struct lgmagic_motion *m)
{
	const s64 size = 285963;	/* 0.0010653 rad/s with 16 + GYRO_MORE bits */

	memset(m, 0, sizeof(*m));
	m->gyro[0][1] = -size;
	m->gyro[1][0] = size;
	m->gyro[2][2] = size;
	m->accel[0][1] = -Q16;
	m->accel[1][0] = Q16;
	m->accel[2][2] = Q16;
	m->dt = 655;
	use_gyro(m);
}

int lgmagic_motion_calibrate(struct lgmagic_motion *m, const u8 *scd, size_t len)
{
	static const u8 start[4] = { 4, 1, 5, 0 };
	s64 gyro[3][3], accel[3][3], turned[3][3], raw[3][3], dt;

	if (len < LGMAGIC_SCD_MIN || memcmp(scd + 1, start, 4))
		return -EINVAL;
	scd += 9;
	/* 1 to 100 ms; full scale 1 to 100 g in m/s2; 0.0001 to 0.1 rad/s per count */
	if (number(scd, 16, &dt) || dt < 65 || dt > 6554 ||
	    table(scd + 2 * 4, 16, raw, accel, 10 * Q16, 1000 * Q16) ||
	    table(scd + 24 * 4, 16 + GYRO_MORE, gyro, turned, 26844, 26843546))
		return -EINVAL;
	m->dt = dt;
	memcpy(m->accel, accel, sizeof(accel));
	memcpy(m->gyro, gyro, sizeof(gyro));
	use_gyro(m);
	return 0;
}

/* Which way is up: carried on by the gyro, corrected by the accelerometer when only gravity pulls on it */
static void find_up(struct lgmagic_motion *m, const s64 speed[3], const s16 accel[3])
{
	s64 in[3], a[3], c[3], n, gain;
	bool good;
	int i;

	for (i = 0; i < 3; i++)
		in[i] = accel[i] * Q16;
	turn(m->accel, in, 0, a);
	n = length(a);
	good = n >= 8 * Q16;
	if (good && m->lying >= LEARN_REPORTS)
		m->one_g = m->one_g ? m->one_g + div_s64(n - m->one_g, 16) : n;
	if (good && m->one_g)
		good = abs(n - m->one_g) * 100 < m->one_g * 15;
	if (good) {
		/* smaller first: 32768 counts are too much for the multiplications */
		for (i = 0; i < 3; i++)
			a[i] = div64_s64(a[i], (n >> 16) ?: 1);
		good = unit(a);
	}
	if (!m->up_ok) {
		if (good) {
			memcpy(m->up, a, sizeof(a));
			m->up_ok = true;
		}
		return;
	}
	cross(speed, m->up, c);
	for (i = 0; i < 3; i++)
		m->up[i] -= mul(c[i], m->dt);
	if (good) {
		/* takes 1 s, quicker while it is held still */
		gain = m->still >= STILL_REPORTS ? 10 * m->dt : m->dt;
		for (i = 0; i < 3; i++)
			m->up[i] += mul(min_t(s64, gain, Q16), a[i] - m->up[i]);
	}
	m->up_ok = unit(m->up);
}

void lgmagic_motion_feed(struct lgmagic_motion *m, const s16 gyro[3], const s16 accel[3],
			 int px_per_rad, int move[2])
{
	s64 in[3], speed[3], r[3], down[3], way[3], n, d[2];
	int i;

	move[0] = move[1] = 0;
	for (i = 0; i < 3; i++)
		in[i] = gyro[i] * Q16 - m->bias[i];
	turn(m->gyro, in, GYRO_MORE, speed);
	n = length(speed);

	if (n < STILL_SPEED)
		m->still++;
	else
		m->still = 0;
	/* A gyro that is a bit off looks like a slow movement. It is one if the remote is in a hand */
	m->lying = n < BIAS_SPEED ? m->lying + 1 : 0;
	for (i = 0; i < 3; i++) {
		if (abs(gyro[i] * Q16 - m->mean[i]) > TREMBLE)
			m->lying = 0;
		m->mean[i] += div_s64(gyro[i] * Q16 - m->mean[i], 8);
	}
	if (m->lying >= LEARN_REPORTS)
		for (i = 0; i < 3; i++)
			m->bias[i] += div_s64(gyro[i] * Q16 - m->bias[i], 32);

	find_up(m, speed, accel);
	if (!m->up_ok)
		return;

	/* right and down on the screen, however the remote is turned in the hand */
	cross(m->up, m->point, r);
	if (length(r) > Q16 / 5 && unit(r)) {
		memcpy(m->right, r, sizeof(r));
		m->right_ok = true;
	}
	if (!m->right_ok)	/* it points straight up or down */
		return;
	cross(m->point, m->right, down);
	if (!unit(down))
		return;
	if (m->still >= STILL_REPORTS) {
		m->rest[0] = m->rest[1] = 0;
		return;
	}
	cross(speed, m->point, way);
	d[0] = dot(way, m->right);
	d[1] = dot(way, down);
	for (i = 0; i < 2; i++) {
		m->rest[i] -= mul(d[i] * px_per_rad, m->dt);
		move[i] = div_s64(m->rest[i], 65536);
		m->rest[i] -= move[i] * Q16;
	}
}

/* Shaken from side to side? Every swing has to go the other way than the one before */
bool lgmagic_motion_shaken(struct lgmagic_motion *m, const s16 gyro[3], int deg_per_s, int swings)
{
	s64 in[3] = { gyro[0] * Q16, gyro[1] * Q16, gyro[2] * Q16 }, speed[3];
	s64 side, limit = deg_per_s * 1144LL;
	int dir;

	if (m->swings && ++m->swing_age > SWING_REPORTS)
		m->swings = m->swing_dir = 0;
	turn(m->gyro, in, GYRO_MORE, speed);
	side = abs(speed[2]);
	if (side < limit || side < abs(speed[0]) || side < abs(speed[1]))
		return false;
	dir = speed[2] > 0 ? 1 : -1;
	if (dir == m->swing_dir)
		return false;
	m->swing_dir = dir;
	m->swing_age = 0;
	if (++m->swings < swings)
		return false;
	m->swings = m->swing_dir = 0;
	return true;
}
