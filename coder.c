/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:52:36 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 17:16:08 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_deadline(t_coder *c)
{
	long	deadline;

	pthread_mutex_lock(&c->mtx);
	deadline = c->last_start + c->sim->cfg.burnout;
	pthread_mutex_unlock(&c->mtx);
	return (deadline);
}

static int	grab_both(t_coder *c)
{
	if (!take_dongle(c, c->first))
		return (0);
	log_state(c, "has taken a dongle");
	if (!take_dongle(c, c->second))
	{
		release_dongle(c, c->first);
		return (0);
	}
	log_state(c, "has taken a dongle");
	return (1);
}

static void	do_compile(t_coder *c)
{
	pthread_mutex_lock(&c->mtx);
	c->last_start = now_ms();
	pthread_mutex_unlock(&c->mtx);
	log_state(c, "is compiling");
	precise_sleep(c->sim, c->sim->cfg.compile);
	pthread_mutex_lock(&c->mtx);
	c->compiles++;
	pthread_mutex_unlock(&c->mtx);
	release_dongle(c, c->first);
	release_dongle(c, c->second);
}

static void	lone_coder(t_coder *c)
{
	if (take_dongle(c, c->first))
		log_state(c, "has taken a dongle");
	while (!is_stopped(c->sim))
		usleep(500);
}

void	*coder_routine(void *arg)
{
	t_coder	*c;

	c = (t_coder *)arg;
	if (c->sim->cfg.n == 1)
	{
		lone_coder(c);
		return (NULL);
	}
	while (!is_stopped(c->sim))
	{
		if (!grab_both(c))
			break ;
		do_compile(c);
		log_state(c, "is debugging");
		precise_sleep(c->sim, c->sim->cfg.debug);
		log_state(c, "is refactoring");
		precise_sleep(c->sim, c->sim->cfg.refactor);
	}
	return (NULL);
}
