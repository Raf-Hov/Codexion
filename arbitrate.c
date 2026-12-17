/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   arbitrate.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 16:00:00 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/17 16:00:02 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	enqueue(t_coder *c)
{
	t_req	req;
	t_sim	*s;

	s = c->sim;
	req.id = c->id;
	req.seq = s->ticket;
	s->ticket++;
	req.key = req.seq;
	if (s->cfg.sched == EDF)
		req.key = get_deadline(c);
	heap_push(&c->left->queue, req);
	heap_push(&c->right->queue, req);
}

static void	grab(t_coder *c)
{
	heap_remove(&c->left->queue, c->id);
	heap_remove(&c->right->queue, c->id);
	c->left->busy = 1;
	c->right->busy = 1;
}

int	acquire(t_coder *c)
{
	t_sim	*s;

	s = c->sim;
	pthread_mutex_lock(&s->sched_mtx);
	enqueue(c);
	while (!is_stopped(s) && !runnable(s, c))
		wait_event(s);
	if (is_stopped(s))
	{
		pthread_mutex_unlock(&s->sched_mtx);
		return (0);
	}
	grab(c);
	pthread_mutex_unlock(&s->sched_mtx);
	return (1);
}

void	release_both(t_coder *c)
{
	t_sim	*s;
	long	avail;

	s = c->sim;
	pthread_mutex_lock(&s->sched_mtx);
	avail = now_ms() + s->cfg.cooldown;
	c->left->busy = 0;
	c->left->available_at = avail;
	c->right->busy = 0;
	c->right->available_at = avail;
	pthread_cond_broadcast(&s->sched_cond);
	pthread_mutex_unlock(&s->sched_mtx);
}
