/*
 * Pointer maths for LG's Magic Remote, see lgmagic-motion.c
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 */
#ifndef LGMAGIC_MOTION_H
#define LGMAGIC_MOTION_H
#include <linux/types.h>

#define Q16		65536LL		/* all numbers here are 16.16 fixed point */
#define LGMAGIC_SCD_MIN	141		/* the calibration up to the end of the gyro table */
#define LGMAGIC_SCD_MAX	512

struct lgmagic_motion {
	/* from the remote's calibration */
	s64 gyro[3][3];		/* rad/s per count */
	s64 accel[3][3];	/* turns the accelerometer, no scale */
	s64 point[3];		/* the direction the remote points in */
	s64 dt;			/* seconds between two reports */
	/* learned while it is used */
	s64 bias[3];		/* gyro counts when nothing moves */
	s64 one_g;		/* accelerometer counts of 1 g, 0 = not known yet */
	s64 up[3], right[3];
	s64 rest[2];		/* parts of a pixel still to be moved */
	bool up_ok, right_ok;
	s64 mean[3];		/* what the gyro said lately */
	int still;		/* reports in a row without movement */
	int lying;		/* reports in a row without even the trembling of a hand */
	/* the shake that shows the pointer */
	int swings, swing_dir, swing_age;
};

void lgmagic_motion_init(struct lgmagic_motion *m);
int lgmagic_motion_calibrate(struct lgmagic_motion *m, const u8 *scd, size_t len);
void lgmagic_motion_feed(struct lgmagic_motion *m, const s16 gyro[3], const s16 accel[3],
			 int px_per_rad, int move[2]);
bool lgmagic_motion_shaken(struct lgmagic_motion *m, const s16 gyro[3], int deg_per_s, int swings);
#endif
