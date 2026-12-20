classdef RobotRaconteurRate < handle
	% RobotRaconteurRate Rate to stabilize a loop
    %    Rate is used to stabilize the period of a loop. Use
	%    RobotRaconteur.CreateRate() to create rates. Call r.Sleep() once
	%    each loop iteration to sleep until the current period ends.
	%
	%    See also RobotRaconteur.CreateRate
	properties (Access = private)
		id
	end

	methods
		function obj=RobotRaconteurRate(frequency)
			obj.id=RobotRaconteurMex('CreateRate',frequency);
		end

		function Sleep(obj)
			% Sleep Sleep the calling thread until the current loop period expires
			RobotRaconteurMex('SleepRate',obj.id);
		end

		function delete(obj)
			RobotRaconteurMex('DeleteRate',obj.id);
		end

	end


end
