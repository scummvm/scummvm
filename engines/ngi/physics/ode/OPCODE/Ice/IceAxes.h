///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 *	Contains axes definition.
 *	\file		IceAxes.h
 *	\author		Pierre Terdiman
 *	\date		January, 29, 2000
 */
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Include Guard
#ifndef __ICEAXES_H__
#define __ICEAXES_H__

	enum PointComponent
	{
		AXIS_X					= 0,
		AXIS_Y					= 1,
		AXIS_Z					= 2,
		AXIS_W					= 3,

		_FORCE_DWORD		= 0x7fffffff
	};

	enum AxisOrder
	{
		AXES_XYZ			= (AXIS_X)|(AXIS_Y<<2)|(AXIS_Z<<4),
		AXES_XZY			= (AXIS_X)|(AXIS_Z<<2)|(AXIS_Y<<4),
		AXES_YXZ			= (AXIS_Y)|(AXIS_X<<2)|(AXIS_Z<<4),
		AXES_YZX			= (AXIS_Y)|(AXIS_Z<<2)|(AXIS_X<<4),
		AXES_ZXY			= (AXIS_Z)|(AXIS_X<<2)|(AXIS_Y<<4),
		AXES_ZYX			= (AXIS_Z)|(AXIS_Y<<2)|(AXIS_X<<4),

		AXES_FORCE_DWORD	= 0x7fffffff
	};

	class ICEMATHS_API Axes
	{
		public:

		inline_			Axes(AxisOrder order)
						{
							mAxis0 = (order   ) & 3;
							mAxis1 = (order>>2) & 3;
							mAxis2 = (order>>4) & 3;
						}
		inline_			~Axes()		{}

				udword	mAxis0;
				udword	mAxis1;
				udword	mAxis2;
	};

#endif // __ICEAXES_H__
