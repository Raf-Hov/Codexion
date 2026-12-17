/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 16:00:44 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/17 16:00:46 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_sync(t_sim *sim)
{
	if (pthread_mutex_init(&sim->mtx, NULL) != 0)
		return (0);
	if (pthread_mutex_init(&sim->sched_mtx, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->mtx);
		return (0);
	}
	if (pthread_cond_init(&sim->sched_cond, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->mtx);
		pthread_mutex_destroy(&sim->sched_mtx);
		return (0);
	}
	sim->sinit = 1;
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
		sim->dongles[i].busy = 0;
		sim->dongles[i].available_at = 0;
		if (!heap_init(&sim->dongles[i].queue, 2))
			return (0);
		sim->dinit++;
		i++;
	}
	return (1);
}

static void	fill_coder(t_sim *sim, int i)
{
	t_coder	*c;

	c = &sim->coders[i];
	c->id = i + 1;
	c->compiles = 0;
	c->last_start = sim->start;
	c->sim = sim;
	c->left = &sim->dongles[i];
	c->right = &sim->dongles[(i + 1) % sim->cfg.n];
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
	if (!init_sync(sim))
		return (0);
	sim->start = now_ms();
	if (!init_dongles(sim) || !init_coders(sim))
	{
		cleanup(sim);
		return (0);
	}
	return (1);
}
