/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rafhovha <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 15:56:20 by rafhovha          #+#    #+#             */
/*   Updated: 2026/12/09 17:06:51 by rafhovha         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	launch(t_sim *sim)
{
	t_coder	*c;
	int		i;

	i = 0;
	while (i < sim->cfg.n)
	{
		c = &sim->coders[i];
		if (pthread_create(&c->thread, NULL, coder_routine, c) != 0)
			return (0);
		sim->started++;
		i++;
	}
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
		return (0);
	sim->mon_started = 1;
	return (1);
}

static void	join_all(t_sim *sim)
{
	int	i;

	if (sim->mon_started)
		pthread_join(sim->monitor, NULL);
	i = 0;
	while (i < sim->started)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}

int	main(int ac, char **av)
{
	t_sim	sim;

	memset(&sim, 0, sizeof(t_sim));
	if (!parse_args(ac, av, &sim.cfg))
	{
		fprintf(stderr, "Usage: %s number_of_coders time_to_burnout "
			"time_to_compile time_to_debug time_to_refactor "
			"number_of_compiles_required dongle_cooldown "
			"scheduler(fifo|edf)\n", av[0]);
		return (1);
	}
	if (!init_sim(&sim))
		return (1);
	if (!launch(&sim))
	{
		fprintf(stderr, "Error: thread creation failed\n");
		stop_sim(&sim);
	}
	join_all(&sim);
	cleanup(&sim);
	return (0);
}
