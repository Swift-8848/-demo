/*
 * Copyright (C) 2022  Allwinnertech
 * Author: zhangxuswc <zhangxuswc@allwinnertech.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef _pq_de21x_h_
#define _pq_de21x_h_

/* register_data define if protocol.h */
struct register_data;
int de21x_set_peak(const char *data, int size);
int de21x_get_peak(char *data, int size);
int de21x_set_lti(const char *data, int size);
int de21x_get_lti(char *data, int size);
int de21x_set_dci(const char *data, int size);
int de21x_get_dci(char *data, int size);
int de21x_set_ftd(const char *data, int size);
int de21x_get_ftd(char *data, int size);
int de21x_set_dlc(const char *data, int size);
int de21x_get_dlc(char *data, int size);
int de21x_set_ctc(const char *data, int size);
int de21x_get_ctc(char *data, int size);
#endif
