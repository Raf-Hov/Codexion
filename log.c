/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:56:13 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 17:07:49 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	log_state(t_coder *c, const char *msg)
{
	t_sim	*sim;

	sim = c->sim;
	pthread_mutex_lock(&sim->mtx);
	if (!sim->stop)
		printf("%ld %d %s\n", now_ms() - sim->start, c->id, msg);
	pthread_mutex_unlock(&sim->mtx);
}

void	declare_burnout(t_sim *sim, int id)
{
	pthread_mutex_lock(&sim->mtx);
	if (!sim->stop)
	{
		sim->stop = 1;
		printf("%ld %d burned out\n", now_ms() - sim->start, id);
	}
	pthread_mutex_unlock(&sim->mtx);
	wake_all(sim);
}
