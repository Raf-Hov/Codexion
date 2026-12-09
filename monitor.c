/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 16:03:52 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 16:05:19 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	wake_all(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->cfg.n)
	{
		pthread_mutex_lock(&sim->dongles[i].mtx);
		pthread_cond_broadcast(&sim->dongles[i].cond);
		pthread_mutex_unlock(&sim->dongles[i].mtx);
		i++;
	}
}

void	stop_sim(t_sim *sim)
{
	pthread_mutex_lock(&sim->mtx);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->mtx);
	wake_all(sim);
}

static int	check_coder(t_sim *sim, t_coder *c, int *done)
{
	int	burned;

	pthread_mutex_lock(&c->mtx);
	burned = (now_ms() - c->last_start >= sim->cfg.burnout);
	if (c->compiles < sim->cfg.required)
		*done = 0;
	pthread_mutex_unlock(&c->mtx);
	return (burned);
}

static int	scan_coders(t_sim *sim, int *done)
{
	int	i;

	i = 0;
	*done = 1;
	while (i < sim->cfg.n)
	{
		if (check_coder(sim, &sim->coders[i], done))
			return (sim->coders[i].id);
		i++;
	}
	return (0);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	int		done;
	int		burned_id;

	sim = (t_sim *)arg;
	while (!is_stopped(sim))
	{
		burned_id = scan_coders(sim, &done);
		if (burned_id)
		{
			declare_burnout(sim, burned_id);
			return (NULL);
		}
		if (done)
		{
			stop_sim(sim);
			return (NULL);
		}
		usleep(500);
	}
	return (NULL);
}
