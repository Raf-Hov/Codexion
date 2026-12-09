/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:56:08 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 17:09:15 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_one_dongle(t_dongle *d)
{
	d->busy = 0;
	d->available_at = 0;
	d->seq = 0;
	if (!heap_init(&d->queue, 2))
		return (0);
	if (pthread_mutex_init(&d->mtx, NULL) != 0)
	{
		free(d->queue.data);
		return (0);
	}
	if (pthread_cond_init(&d->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&d->mtx);
		free(d->queue.data);
		return (0);
	}
	return (1);
}

static int	init_dongles(t_sim *sim)
{
	int	i;

	sim->dongles = malloc(sizeof(t_dongle) * sim->cfg.n);
	if (!sim->dongles)
		return (0);
	i = 0;
	while (i < sim->cfg.n)
	{
		if (!init_one_dongle(&sim->dongles[i]))
			return (0);
		sim->dinit++;
		i++;
	}
	return (1);
}

static void	fill_coder(t_sim *sim, int i)
{
	t_coder	*c;
	int		l;
	int		r;

	c = &sim->coders[i];
	l = i;
	r = (i + 1) % sim->cfg.n;
	c->id = i + 1;
	c->compiles = 0;
	c->last_start = sim->start;
	c->sim = sim;
	c->first = &sim->dongles[l];
	c->second = &sim->dongles[r];
	if (l > r)
	{
		c->first = &sim->dongles[r];
		c->second = &sim->dongles[l];
	}
}

static int	init_coders(t_sim *sim)
{
	int	i;

	sim->coders = malloc(sizeof(t_coder) * sim->cfg.n);
	if (!sim->coders)
		return (0);
	i = 0;
	while (i < sim->cfg.n)
	{
		fill_coder(sim, i);
		if (pthread_mutex_init(&sim->coders[i].mtx, NULL) != 0)
			return (0);
		sim->cinit++;
		i++;
	}
	return (1);
}

int	init_sim(t_sim *sim)
{
	if (pthread_mutex_init(&sim->mtx, NULL) != 0)
		return (0);
	sim->start = now_ms();
	if (!init_dongles(sim) || !init_coders(sim))
	{
		cleanup(sim);
		return (0);
	}
	return (1);
}
