/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 16:00:29 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/17 16:00:30 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	ready(t_coder *c)
{
	long	now;

	now = now_ms();
	return (!c->left->busy && !c->right->busy
		&& now >= c->left->available_at && now >= c->right->available_at);
}

static int	blocked_by(t_sim *s, t_dongle *d, t_coder *me)
{
	t_coder	*w;

	if (d->queue.size == 0)
		return (0);
	w = &s->coders[d->queue.data[0].id - 1];
	if (w == me)
		return (0);
	return (runnable(s, w));
}

int	runnable(t_sim *s, t_coder *c)
{
	if (!ready(c))
		return (0);
	if (blocked_by(s, c->left, c) || blocked_by(s, c->right, c))
		return (0);
	return (1);
}

static long	next_expiry(t_sim *s)
{
	long	now;
	long	next;
	int		i;

	now = now_ms();
	next = 0;
	i = 0;
	while (i < s->cfg.n)
	{
		if (s->dongles[i].available_at > now
			&& (next == 0 || s->dongles[i].available_at < next))
			next = s->dongles[i].available_at;
		i++;
	}
	return (next);
}

void	wait_event(t_sim *s)
{
	struct timespec	ts;
	long			next;

	next = next_expiry(s);
	if (next == 0)
	{
		pthread_cond_wait(&s->sched_cond, &s->sched_mtx);
		return ;
	}
	ts.tv_sec = next / 1000;
	ts.tv_nsec = (next % 1000) * 1000000L;
	pthread_cond_timedwait(&s->sched_cond, &s->sched_mtx, &ts);
}
