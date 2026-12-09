/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:53:02 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 17:12:04 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static	int	can_take(t_dongle *d, int id)
{
	return (d->queue.size > 0 && d->queue.data[0].id == id && !d->busy);
}

static	void	wait_until(t_dongle *d, long abs_ms)
{
	struct timespec	ts;

	ts.tv_sec = abs_ms / 1000;
	ts.tv_nsec = (abs_ms % 1000) * 1000000L;
	pthread_cond_timedwait(&d->cond, &d->mtx, &ts);
}

static int	try_take(t_dongle *d, int id)
{
	if (!can_take(d, id))
	{
		pthread_cond_wait(&d->cond, &d->mtx);
		return (0);
	}
	if (now_ms() < d->available_at)
	{
		wait_until(d, d->available_at);
		return (0);
	}
	heap_pop(&d->queue);
	d->busy = 1;
	return (1);
}

int	take_dongle(t_coder *c, t_dongle *d)
{
	t_req	req;
	int		got;

	req.id = c->id;
	req.key = 0;
	if (c->sim->cfg.sched == EDF)
		req.key = get_deadline(c);
	pthread_mutex_lock(&d->mtx);
	req.seq = d->seq;
	d->seq++;
	heap_push(&d->queue, req);
	got = 0;
	while (!got && !is_stopped(c->sim))
		got = try_take(d, c->id);
	pthread_mutex_unlock(&d->mtx);
	return (got);
}

void	release_dongle(t_coder *c, t_dongle *d)
{
	pthread_mutex_lock(&d->mtx);
	d->busy = 0;
	d->available_at = now_ms() + c->sim->cfg.cooldown;
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mtx);
}
